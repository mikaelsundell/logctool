# Color and chart verification

Build with OpenColorIO 2.5, OpenImageIO and Imath, then run:

```sh
ctest --test-dir build -C Debug --output-on-failure
```

`color_transforms` verifies native LogC3 round trips at all 11 supported EIs,
native LogC4 round trips at all 16 supported EIs, EI-independent LogC4 values,
black/reference gray/full signal, and the negative/toe/HDR branches. Native
LogC4 is compared with the pinned config's analytic curve. Every complete output
pair is compared with a direct OCIO color-space processor on neutral, primary,
negative and HDR samples. Independent ARRI AWG3-to-AP0, ACES AP0-to-AP1, and AWG4
luminance references check gamut processing and metadata math. Linear outputs
must preserve negative and HDR values. Decoded scene luminance is checked for
every output pair.

`ocio_config` runs `ociocheck` against the bundled config when available.

`chart_outputs` exercises all three chart types and all output pairs with
labels enabled, checking their actual gamut/curve/description metadata. It
checks native EI pixels, linear highlights, unsigned clipping, neutral Lab D50
white adaptation to AWG3/AWG4, 10-bit DPX for LogC3 and LogC4, sRGB preview
pixels, RGB-lattice EXR output, and diagnostic cube headers and scene-luminance bands. It verifies
retired transforms/backends and invalid options fail.

The preview script is executed to render its three PNGs. All batch scripts are
also run against a recording executable, checking all 145 unique filenames
(138 data charts, four bonus EXRs, and three previews), precision, labels, and
exact agreement with README download links. Legacy input LUTs must be absent. Generated test
images and manifests use temporary directories and are removed after the run.

The bonus converter is also exercised on an RGBA PNG fixture, checking sRGB
linearization, alpha preservation, 4K/2K dimensions, and RGB-cube endpoints.

Generated LogC3/LogC4 step rows and ramps are checked at every column against
independent transfer-function equations. Regression checks also require EI160
10-bit DPX highlights to saturate rather than wrap, and sRGB DPX to retain a
user-defined transfer tag and its encoding description.

Native AWG3/AWG4 RGB↔XYZ matrices are checked against ARRI’s published
matrices, including basis vectors, D65 normalization, inverse round trips, and
negative/HDR values. Native log and linear processors are constructed with a
missing config, and all three chart types are rendered in a fixture with no
OCIO config directory. Additional camera/CG outputs must still use OCIO.

Gamut metadata and diagnostic luminance are separate from `NativeGamut`, whose
conversion API supports only AWG3/AWG4. Tests check published Rec.709/AP1/AP0
luminance coefficients and white normalization for all metadata gamuts.
