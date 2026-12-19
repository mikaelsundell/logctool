#!/usr/bin/env python3
"""Verify native/OCIO chart pixels, labels, metadata, scripts and download manifests."""
import colorsys
import json
import math
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

executable, source, image_tool, color_tool = map(pathlib.Path, sys.argv[1:])
with tempfile.TemporaryDirectory(prefix='logctool-charts-') as name:
    work = pathlib.Path(name)
    shutil.copy2(executable, work / 'logctool')
    (work / 'resources').symlink_to(source / 'resources', target_is_directory=True)
    (work / 'fonts').symlink_to(source / 'fonts', target_is_directory=True)

    def run(args, success=True, cwd=work, env=None):
        result = subprocess.run([str(a) for a in args], cwd=cwd, text=True, env=env,
                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        failed = result.returncode != 0 or 'error:' in result.stdout.lower()
        if failed == success:
            raise AssertionError(f'{args}\n{result.stdout}')
        return result.stdout

    def chart(filename, *options, labels=False):
        args = ['./logctool', '--outputwidth', '512', '--outputheight', '256',
                '--outputfilename', filename, *options]
        if not labels:
            args.append('--outputnolabels')
        output = run(args)
        assert (work / filename).stat().st_size > 0
        return output

    def info(filename):
        return run([image_tool, '--info', '-v', work / filename])

    def pixel(filename, x=255, y=20):
        return json.loads(run([color_tool, '--pixel', work / filename, str(x), str(y)]))

    def close(actual, expected, tolerance=2e-6):
        assert len(actual) == len(expected)
        assert all(math.isfinite(a) and abs(a-b) <= tolerance for a,b in zip(actual,expected)), (actual,expected)

    linear = ('AWG3Linear', 'AWG4Linear', 'Rec709Linear', 'ACEScg', 'ACES2065-1')
    native_encodings=('LogC3','LogC4','AWG3Linear','AWG4Linear')
    pairs = {'LogC3': ('AWG3', 'LogC3'), 'LogC4': ('AWG4', 'LogC4'),
             'CanonLog2': ('Cinema Gamut D55', 'Canon Log2'), 'CanonLog3': ('Cinema Gamut D55', 'Canon Log3'),
             'SonySLog3': ('S-Gamut3', 'S-Log3'), 'SonySLog3Cine': ('S-Gamut3.Cine', 'S-Log3'),
             'REDLog3G10': ('REDWideGamutRGB', 'Log3G10'), 'Rec709': ('Rec.709', 'Rec.709'),
             'sRGB': ('Rec.709', 'sRGB'), 'AWG3Linear': ('AWG3', 'Linear'),
             'AWG4Linear': ('AWG4', 'Linear'), 'Rec709Linear': ('Rec.709', 'Linear'),
             'ACEScg': ('ACEScg', 'Linear'), 'ACES2065-1': ('ACES2065-1', 'Linear')}
    for kind in ('stepchart', 'classic', 'digitalsg'):
        for encoding, (gamut, transfer) in pairs.items():
            filename = f'{kind}_{encoding}.exr'
            output = chart(filename, '--outputtype', kind, '--transform', encoding, labels=True)
            metadata = info(filename)
            assert f'logctool:ColorSpace: "{gamut}"' in metadata, metadata
            assert f'logctool:TransferFunction: "{transfer}"' in metadata
            assert f'logctool:Description: "{gamut} / {transfer}' in metadata
            assert f'chart: {gamut} / {transfer}' in output
            backend='native' if encoding in native_encodings else 'ocio'
            assert f'logctool:TransformBackend: "{backend}"' in metadata
            assert 'chromaticities:' in metadata
            if encoding in ('LogC3', 'LogC4'):
                assert 'logctool:ExposureIndex: 800' in metadata
            elif encoding not in ('AWG3Linear', 'AWG4Linear'):
                assert 'logctool:ExposureIndex:' not in metadata
            if encoding in linear:
                assert 'Linear' in metadata

    # Native CLI selectors and actual pixel values, independent of title metadata.
    for version, gray in (('LogC3', .3910068), ('LogC4', .2783958365482653)):
        for ei in ((160,800,1600) if version=='LogC3' else (160,800,2560,4800,6400)):
            filename = f'{version}_ei{ei}.exr'
            chart(filename, '--logc', version, '--ei', ei)
            if version=='LogC4' or ei==800:
                close(pixel(filename), [gray]*3)
            assert f'logctool:ExposureIndex: {ei}' in info(filename)
        chart(f'{version}_linear.exr','--logc',version,'--outputlinear')
        close(pixel(f'{version}_linear.exr'), [.18]*3)
        close(pixel(f'{version}_linear.exr',500), [46.08]*3, 1e-5)
    assert abs(pixel('LogC3_ei160.exr',500)[0]-pixel('LogC3_ei1600.exr',500)[0]) > .01

    # Check every column of the generated step row and continuous ramp against
    # the published equations, independently of the OCIO reference processor.
    coordinates=work/'native_ramp.points'
    coordinates.write_text(''.join(f'{x} {y}\n' for y in (20,200) for x in range(512)))
    a4=(2**18-16)/117.45
    for version in ('LogC3','LogC4'):
        samples=json.loads(run([color_tool,'--pixels',work/f'{version}_ei800.exr',coordinates]))
        assert len(samples)==1024
        for i,rgb in enumerate(samples):
            x=i%512
            stop=min(16,x//30)-8 if i<512 else x/512*16-8
            scene_exposure=.18*2**stop
            expected=(.247190*math.log10(5.555556*scene_exposure+.052272)+.385537
                      if scene_exposure>.010591 else 5.367655*scene_exposure+.092809) if version=='LogC3' else (
                          (math.log2(a4*scene_exposure+64)-6)*(928/1023)/14+95/1023)
            close(rgb,[expected]*3,3e-7)

    # Float retains HDR; unsigned file storage saturates only during writing.
    for precision, suffix in (('float','exr'),('uint8','tif'),('uint16','tif'),('uint32','tif')):
        filename = f'srgb_step_{precision}.{suffix}'
        chart(filename, '--dataformat', precision, '--transform', 'sRGB')
        highlight = 1.055*46.08**(1/2.4)-.055
        close(pixel(filename,500), [highlight]*3 if precision=='float' else [1]*3, 8e-6)

    # Neutral Lab D50 fixture validates white adaptation to both native gamuts.
    fixture=work/'neutral_fixture'; fixture.mkdir()
    shutil.copy2(work/'logctool',fixture/'logctool')
    (fixture/'resources').mkdir()
    # Intentionally omit the config directory: all native chart types work without it.
    (fixture/'fonts').symlink_to(source/'fonts',target_is_directory=True)
    shutil.copy2(source/'resources/digitalsg.json',fixture/'resources/digitalsg.json')
    patches=json.loads((source/'resources/classic.json').read_text())
    patches['1']['CIE L*a*b*']={'L*':100,'a*':0,'b*':0}
    (fixture/'resources/classic.json').write_text(json.dumps(patches))
    for version in ('LogC3','LogC4'):
        run(['./logctool','--logc',version,'--outputtype','classic','--outputlinear','--outputnolabels',
             '--outputwidth','512','--outputheight','256','--outputfilename',f'{version}.exr'],cwd=fixture)
        close(pixel(fixture/f'{version}.exr',40,40),[1,1,1],3e-6)

    for encoding in native_encodings:
        for kind in ('stepchart','classic','digitalsg'):
            output=fixture/f'{encoding}_{kind}.exr'
            run(['./logctool','--transform',encoding,'--ocioconfig','missing.ocio',
                 '--outputtype',kind,'--outputwidth','512','--outputheight','256',
                 '--outputfilename',output],cwd=fixture)
            assert 'logctool:TransformBackend: "native"' in info(output)
    run(['./logctool','--transform','ACEScg','--outputfilename','requires_config.exr'],success=False,cwd=fixture)

    for version, precision in (('LogC3','uint10'),('LogC4','uint10')):
        chart(f'{version}.dpx','--logc',version,'--dataformat',precision)
        metadata=info(f'{version}.dpx')
        assert 'dpx:Transfer: "Logarithmic"' in metadata
        assert 'dpx:Colorimetric: "User defined"' in metadata
        close(pixel(f'{version}.dpx'),[.3910068 if version=='LogC3' else .2783958365]*3,
              1/1023 if precision=='uint10' else 1/65535)

    # At EI160 the +8-stop LogC3 signal exceeds 1. The original integer
    # staging wrapped it to approximately 0.029; DPX storage must saturate.
    chart('LogC3_ei160_highlight.dpx','--ei','160','--dataformat','uint10')
    close(pixel('LogC3_ei160_highlight.dpx',500),[1,1,1])

    # OIIO infers BT.709 from its sRGB alias unless the writer is given an
    # explicit user-defined transfer without that overriding color-space tag.
    for kind in ('stepchart','classic','digitalsg'):
        filename=f'srgb_{kind}.dpx'
        chart(filename,'--transform','sRGB','--outputtype',kind,'--dataformat','uint10')
        metadata=info(filename)
        assert 'dpx:Transfer: "User defined"' in metadata, metadata
        assert 'ImageDescription: "Rec.709 / sRGB"' in metadata, metadata

    # Diagnostic LUTs are outputs, never chart-generation inputs.
    chart('reference.exr','--outputcolorcubefile','cube.exr',
          '--outputfalsecolorcubefile','falsecolor.cube','--outputstopscubefile','stops.cube')
    assert '1089 x' in info('cube.exr')
    close(pixel('cube.exr',0,0),[0,1,0])
    close(pixel('cube.exr',1088,32),[1,0,1])
    for filename in ('falsecolor.cube','stops.cube'):
        contents=(work/filename).read_text()
        assert 'LUT_3D_SIZE 33' in contents and 'AWG3 / LogC3 EI:800' in contents
    chart('logc4_diagnostic.exr','--logc','LogC4','--outputstopscubefile','logc4_stops.cube')
    assert 'AWG4 / LogC4 EI:800' in (work/'logc4_stops.cube').read_text()

    def decode_logc(value):
        return ((10**((value-.385537)/.247190)-.052272)/5.555556
                if value>5.367655*.010591+.092809 else (value-.092809)/5.367655)
    def srgb_decode(value):
        return value/12.92 if value<=.04045 else ((value+.055)/1.055)**2.4
    false_colors=[tuple(map(float,line.split())) for line in (work/'falsecolor.cube').read_text().splitlines()
                  if line and line[0] in '0123456789-.']
    assert len(false_colors)==33**3
    for ri,gi,bi in [(5,12,8),(10,9,13),(16,6,6),(0,0,0),(32,32,32)]:
        luminance=sum(w*decode_logc(v/32) for w,v in zip((.291954,.823841,-.115795),(ri,gi,bi)))
        bands=[(-6,250,.6,.6),(-4,200,.6,.6),(0,90,.1,.5),(1,330,.8,.9),(2.5,50,.8,.9),(6,5,.6,1)]
        color=next((band for band in bands if luminance<=.18*2**(band[0]+.5)),bands[-1])
        expected=[srgb_decode(v) for v in colorsys.hsv_to_rgb(color[1]/360,color[2],color[3])]
        close(false_colors[ri+gi*33+bi*33*33],expected)

    run(['bash',source/'scripts/readmecharts.sh'])
    previews=list(work.glob('*_DCI_2K.png'))
    assert {p.name for p in previews} == {f'logctool_Rec709_sRGB_{kind}_DCI_2K.png'
        for kind in ('stepchart','classic','digitalsg')}
    for path in previews:
        assert 'oiio:ColorSpace: "sRGB"' in info(path)
    chart('classic_linear.exr','--outputtype','classic','--transform','Rec709Linear')
    rec709=pixel('classic_linear.exr',20,20)
    srgb=[12.92*v if v<=.0031308 else 1.055*v**(1/2.4)-.055 for v in rec709]
    close(pixel('logctool_Rec709_sRGB_classic_DCI_2K.png',80,80),
          [min(1,max(0,v)) for v in srgb],1/255+1e-6)

    # Exercise the bonus converter on a small RGBA source, checking actual
    # sRGB decoding and alpha preservation without rerendering the full-size asset.
    bonus_source=work/'bonus_source.png'
    run([image_tool,work/'logctool_Rec709_sRGB_classic_DCI_2K.png',
         '--ch','R,G,B,A=0.5','-o',bonus_source])
    bonus_env=dict(os.environ, LOGCTOOL=str(work/'logctool'), OIIOTOOL=str(image_tool),
                   OUTPUT_DIR=str(work/'bonus'), CG_CHART_SOURCE=str(bonus_source),
                   CG_CHART_INPUTSPACE="sRGB Encoded Rec.709 (sRGB)")
    run(['bash',source/'scripts/bonuscharts.sh'],env=bonus_env)
    converted='bonus/logctool_cg_chart_linear.exr'
    metadata=info(converted)
    assert 'float' in metadata and '4 channel' in metadata
    assert 'logctool:TransferFunction: "Linear"' in metadata
    run([image_tool,work/converted,'--ch','A','-o',work/'bonus_alpha.exr'])
    close(pixel('bonus_alpha.exr',80,80)[:1],[128/255],1e-7)
    source_rgb=pixel(bonus_source,80,80)
    # Image readers associate alpha: unpremultiply, decode, then reassociate.
    alpha=128/255
    close(pixel(converted,80,80),[srgb_decode(v/alpha)*alpha for v in source_rgb],3e-6)
    for suffix,dimensions in (('DCI_4K','4096 x 2160'),('DCI_2K','2048 x 1080')):
        assert dimensions in info(f'bonus/logctool_cg_chart_linear_{suffix}.exr')
    cube='bonus/logctool_colorcube.exr'
    close(pixel(cube,0,0),[0,1,0])
    close(pixel(cube,1088,32),[1,0,1])

    for retired in ('Cineon','CanonLog','SonySLog1','SonySLog2','REDgamma3','REDgamma4','sRGBPreview'):
        run(['./logctool','--transform',retired,'--outputfilename','retired.exr'],success=False)
    for args in (['--ei','123'],['--logc','LogC4','--ei','2500'],['--logc','LogC5'],
                 ['--transformbackend','lut'],['--transform','ACEScg','--dataformat','uint10'],
                 ['--transform','Rec709Linear','--outputfilename','invalid.png'],
                 ['--transform','Rec709','--ocioconfig','missing.ocio'],
                 ['--outputlinear','--transform','sRGB'],['--outputlinear','--dataformat','uint16'],
                 ['--outputwidth','0']):
        run(['./logctool','--outputfilename','invalid.exr',*args],success=False)

    # Inspect the full batch without rendering all 4K images.
    with tempfile.TemporaryDirectory(prefix='logctool-manifest-') as manifest_dir:
        manifest=pathlib.Path(manifest_dir)
        mock=manifest/'logctool'
        mock.write_text('#!'+sys.executable+'\nimport json,sys\n'
                        'with open("commands.jsonl","a") as f: f.write(json.dumps(sys.argv[1:])+"\\n")\n')
        mock.chmod(0o755)
        mock_oiio=manifest/'oiiotool'
        shutil.copy2(mock,mock_oiio)
        manifest_env=dict(os.environ,OIIOTOOL=str(mock_oiio))
        for script in ('readmecharts.sh','logccharts.sh','bonuscharts.sh'):
            subprocess.run(['bash',str(source/'scripts'/script)],cwd=manifest,check=True,stdout=subprocess.DEVNULL,env=manifest_env)
        commands=[json.loads(line) for line in (manifest/'commands.jsonl').read_text().splitlines()]
        names=set()
        for args in commands:
            flags=('-o',) if '-o' in args else ('--outputcolorcubefile',) if '--outputcolorcubefile' in args else ('--outputfilename',)
            names.update(pathlib.Path(args[i+1]).name for i,arg in enumerate(args) if arg in flags)
        assert len(commands)==143 and len(names)==145, (len(commands),len(names))
        for args in commands:
            assert '--transformbackend' not in args
            if '--outputcolorcubefile' not in args:
                assert '--outputnolabels' not in args
            if '--transform' in args and args[args.index('--transform')+1] in linear:
                assert args[args.index('--dataformat')+1]=='float'
            if '--outputfilename' in args and args[args.index('--outputfilename')+1].endswith('.dpx'):
                assert args[args.index('--dataformat')+1]=='uint10'
        readme=(source/'README.md').read_text()
        linked=set(re.findall(r'https://mikaelsundell\.s3[^)\s]+/([^/)]+)',readme))
        local_previews=re.findall(r'!\[[^\]]*\]\((images/[^)]+\.png)\)',readme)
        assert len(local_previews)==3
        assert readme.index('## Display-ready examples') < readme.index('## Native LogC3 and LogC4 charts')
        for preview in local_previews:
            assert (source/preview).read_bytes().startswith(b'\x89PNG\r\n\x1a\n')
        linked.update(pathlib.Path(preview).name for preview in local_previews)
        assert linked==names, f'Download links and batches differ: {linked ^ names}'
    assert not list((source/'resources').glob('*.cube'))
    print('Passed native/OCIO charts, labels, metadata, diagnostic LUTs, previews, 145 batch filenames, and invalid inputs.')
