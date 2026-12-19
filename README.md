# Logctool

## Introduction

Logctool generates labeled exposure stepcharts, ColorChecker Classic, and Digital SG reference charts. Native **LogC3 / ARRI Wide Gamut 3** and **LogC4 / ARRI Wide Gamut 4** are the core chart families. Additional camera and CG charts use complete color-space conversions from the bundled OCIO ACES Studio config.

## Contents

- [Introduction](#introduction)
- [Changelog](#changelog)
- [Display-ready examples](#display-ready-examples)
- [Native LogC3 and LogC4 charts](#native-logc3-and-logc4-charts)
- [OCIO camera and encoded Rec.709 charts](#ocio-camera-and-encoded-rec709-charts)
- [CG charts](#cg-charts)
- [Bonus charts](#bonus-charts)
- [Usage](#usage)
- [Supported output pairs](#supported-output-pairs)
- [Batch generation](#batch-generation)
- [Metadata and range](#metadata-and-range)
- [Diagnostic cubes](#diagnostic-cubes)
- [Building](#building)
- [Verification](#verification)
- [Project and resources](#project-and-resources)
- [License](#license)

## Changelog

| Date       | Description                             |
|------------|-----------------------------------------|
| 2026-12-19 | Added native LogC4, complete OCIO camera/CG pairs, linear EXR bonus charts, and updated chart styling |
| 2026-06-04 | Added colorcube output |
| 2025-08-29 | Added digitalsg output type |
| 2025-08-27 | Fixed bg color issue, now in log |
| 2025-08-27 | Added new output type digitalsg |

## Display-ready examples

These sRGB PNGs show chart layouts and are generated separately by `scripts/readmecharts.sh`. They use a complete scene-linear-to-sRGB conversion with Rec.709 primaries and 8-bit storage. They are not tone-mapped camera previews; high scene exposures clip in the PNG. The camera and CG downloads retain their specified encodings.

![Stepchart — Rec.709 / sRGB](images/logctool_Rec709_sRGB_stepchart_DCI_2K.png)

![ColorChecker Classic — Rec.709 / sRGB](images/logctool_Rec709_sRGB_classic_DCI_2K.png)

![Digital SG — Rec.709 / sRGB](images/logctool_Rec709_sRGB_digitalsg_DCI_2K.png)

## Native LogC3 and LogC4 charts

The batches below use EI800. LogC3 implements ARRI’s EI-dependent relative scene-exposure curve for EI 160, 200, 250, 320, 400, 500, 640, 800, 1000, 1280, and 1600. LogC4 uses ARRI’s EI-independent curve: selecting EI changes chart identification and metadata, not the encoding. LogC4 accepts the ALEXA 35 EI settings 160, 200, 250, 320, 400, 500, 640, 800, 1000, 1280, 1600, 2000, 2560, 3200, 4800, and 6400. These identify relative scene-exposure charts; enhanced-sensitivity sensor processing is not simulated.

All charts carry their actual gamut and curve, with EI on native ARRI charts, output RGB/code values, chart type, dimensions, and filename. Stepcharts cover −8 to +8 stops around 18% scene gray and include a continuous ramp. ColorChecker charts use the supplied Lab D50 measurements, adapted to the scene white before conversion.

The download tables cover all three chart types at DCI 2K and 4K. Generate the same files with `scripts/logccharts.sh`.

| Chart | Color space | Curve | DCI 2K (2048×1080) | DCI 4K (4096×2160) |
| --- | --- | --- | --- | --- |
| Stepchart | AWG3 | LogC3 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG3_LogC3_EI800_stepchart_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG3_LogC3_EI800_stepchart_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG3_LogC3_EI800_stepchart_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG3_LogC3_EI800_stepchart_DCI_4K.dpx) |
| ColorChecker Classic | AWG3 | LogC3 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG3_LogC3_EI800_classic_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG3_LogC3_EI800_classic_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG3_LogC3_EI800_classic_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG3_LogC3_EI800_classic_DCI_4K.dpx) |
| Digital SG | AWG3 | LogC3 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG3_LogC3_EI800_digitalsg_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG3_LogC3_EI800_digitalsg_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG3_LogC3_EI800_digitalsg_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG3_LogC3_EI800_digitalsg_DCI_4K.dpx) |
| Stepchart | AWG3 | Linear | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG3_Linear_EI800_stepchart_DCI_2K.exr) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG3_Linear_EI800_stepchart_DCI_4K.exr) |
| ColorChecker Classic | AWG3 | Linear | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG3_Linear_EI800_classic_DCI_2K.exr) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG3_Linear_EI800_classic_DCI_4K.exr) |
| Digital SG | AWG3 | Linear | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG3_Linear_EI800_digitalsg_DCI_2K.exr) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG3_Linear_EI800_digitalsg_DCI_4K.exr) |
| Stepchart | AWG4 | LogC4 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG4_LogC4_EI800_stepchart_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG4_LogC4_EI800_stepchart_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG4_LogC4_EI800_stepchart_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG4_LogC4_EI800_stepchart_DCI_4K.dpx) |
| ColorChecker Classic | AWG4 | LogC4 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG4_LogC4_EI800_classic_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG4_LogC4_EI800_classic_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG4_LogC4_EI800_classic_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG4_LogC4_EI800_classic_DCI_4K.dpx) |
| Digital SG | AWG4 | LogC4 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG4_LogC4_EI800_digitalsg_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG4_LogC4_EI800_digitalsg_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG4_LogC4_EI800_digitalsg_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG4_LogC4_EI800_digitalsg_DCI_4K.dpx) |
| Stepchart | AWG4 | Linear | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG4_Linear_EI800_stepchart_DCI_2K.exr) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG4_Linear_EI800_stepchart_DCI_4K.exr) |
| ColorChecker Classic | AWG4 | Linear | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG4_Linear_EI800_classic_DCI_2K.exr) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG4_Linear_EI800_classic_DCI_4K.exr) |
| Digital SG | AWG4 | Linear | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG4_Linear_EI800_digitalsg_DCI_2K.exr) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_AWG4_Linear_EI800_digitalsg_DCI_4K.exr) |

AWG3/AWG4 gamut conversion and LogC3/LogC4 encoding are fully native. ColorChecker patches follow Lab D50 → XYZ D65 → AWG3 or AWG4 → LogC3 or LogC4; linear ARRI outputs omit the final encoding. The RGB↔XYZ matrices are normalized from ARRI’s published primaries in double precision. Both gamuts use D65, so conversion between them needs no white-point adaptation. These four ARRI outputs do not load or require an OCIO config. All encoded chart batches, including LogC4, use **10-bit DPX**. Native linear charts use float EXR.

## OCIO camera and encoded Rec.709 charts

Each row is a complete supported gamut/curve pair. Canon Log2/Log3 use Cinema Gamut D55; Sony S-Log3 uses S-Gamut3 or S-Gamut3.Cine; RED Log3G10 uses REDWideGamutRGB. Rec.709 and sRGB use Rec.709 primaries. These charts are generated using the config’s named color spaces, including their exposure conventions and white adaptation. No curve is substituted over AWG3, and no display rendering or tone mapping is applied.

| Chart | Color space | Curve | DCI 2K (2048×1080) | DCI 4K (4096×2160) |
| --- | --- | --- | --- | --- |
| Stepchart | Cinema Gamut D55 | Canon Log2 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog2_stepchart_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog2_stepchart_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog2_stepchart_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog2_stepchart_DCI_4K.dpx) |
| ColorChecker Classic | Cinema Gamut D55 | Canon Log2 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog2_classic_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog2_classic_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog2_classic_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog2_classic_DCI_4K.dpx) |
| Digital SG | Cinema Gamut D55 | Canon Log2 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog2_digitalsg_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog2_digitalsg_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog2_digitalsg_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog2_digitalsg_DCI_4K.dpx) |
| Stepchart | Cinema Gamut D55 | Canon Log3 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog3_stepchart_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog3_stepchart_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog3_stepchart_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog3_stepchart_DCI_4K.dpx) |
| ColorChecker Classic | Cinema Gamut D55 | Canon Log3 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog3_classic_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog3_classic_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog3_classic_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog3_classic_DCI_4K.dpx) |
| Digital SG | Cinema Gamut D55 | Canon Log3 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog3_digitalsg_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog3_digitalsg_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog3_digitalsg_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_CinemaGamutD55_CanonLog3_digitalsg_DCI_4K.dpx) |
| Stepchart | S-Gamut3 | S-Log3 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3_SonySLog3_stepchart_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3_SonySLog3_stepchart_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3_SonySLog3_stepchart_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3_SonySLog3_stepchart_DCI_4K.dpx) |
| ColorChecker Classic | S-Gamut3 | S-Log3 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3_SonySLog3_classic_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3_SonySLog3_classic_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3_SonySLog3_classic_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3_SonySLog3_classic_DCI_4K.dpx) |
| Digital SG | S-Gamut3 | S-Log3 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3_SonySLog3_digitalsg_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3_SonySLog3_digitalsg_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3_SonySLog3_digitalsg_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3_SonySLog3_digitalsg_DCI_4K.dpx) |
| Stepchart | S-Gamut3.Cine | S-Log3 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3Cine_SonySLog3Cine_stepchart_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3Cine_SonySLog3Cine_stepchart_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3Cine_SonySLog3Cine_stepchart_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3Cine_SonySLog3Cine_stepchart_DCI_4K.dpx) |
| ColorChecker Classic | S-Gamut3.Cine | S-Log3 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3Cine_SonySLog3Cine_classic_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3Cine_SonySLog3Cine_classic_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3Cine_SonySLog3Cine_classic_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3Cine_SonySLog3Cine_classic_DCI_4K.dpx) |
| Digital SG | S-Gamut3.Cine | S-Log3 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3Cine_SonySLog3Cine_digitalsg_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3Cine_SonySLog3Cine_digitalsg_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3Cine_SonySLog3Cine_digitalsg_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_SGamut3Cine_SonySLog3Cine_digitalsg_DCI_4K.dpx) |
| Stepchart | REDWideGamutRGB | Log3G10 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_REDWideGamutRGB_REDLog3G10_stepchart_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_REDWideGamutRGB_REDLog3G10_stepchart_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_REDWideGamutRGB_REDLog3G10_stepchart_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_REDWideGamutRGB_REDLog3G10_stepchart_DCI_4K.dpx) |
| ColorChecker Classic | REDWideGamutRGB | Log3G10 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_REDWideGamutRGB_REDLog3G10_classic_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_REDWideGamutRGB_REDLog3G10_classic_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_REDWideGamutRGB_REDLog3G10_classic_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_REDWideGamutRGB_REDLog3G10_classic_DCI_4K.dpx) |
| Digital SG | REDWideGamutRGB | Log3G10 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_REDWideGamutRGB_REDLog3G10_digitalsg_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_REDWideGamutRGB_REDLog3G10_digitalsg_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_REDWideGamutRGB_REDLog3G10_digitalsg_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_REDWideGamutRGB_REDLog3G10_digitalsg_DCI_4K.dpx) |
| Stepchart | Rec.709 | Rec.709 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_Rec709_stepchart_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_Rec709_stepchart_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_Rec709_stepchart_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_Rec709_stepchart_DCI_4K.dpx) |
| ColorChecker Classic | Rec.709 | Rec.709 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_Rec709_classic_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_Rec709_classic_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_Rec709_classic_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_Rec709_classic_DCI_4K.dpx) |
| Digital SG | Rec.709 | Rec.709 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_Rec709_digitalsg_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_Rec709_digitalsg_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_Rec709_digitalsg_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_Rec709_digitalsg_DCI_4K.dpx) |
| Stepchart | Rec.709 | sRGB | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_sRGB_stepchart_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_sRGB_stepchart_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_sRGB_stepchart_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_sRGB_stepchart_DCI_4K.dpx) |
| ColorChecker Classic | Rec.709 | sRGB | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_sRGB_classic_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_sRGB_classic_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_sRGB_classic_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_sRGB_classic_DCI_4K.dpx) |
| Digital SG | Rec.709 | sRGB | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_sRGB_digitalsg_DCI_2K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_sRGB_digitalsg_DCI_2K.dpx) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_sRGB_digitalsg_DCI_4K.exr) · [DPX 10-bit](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_sRGB_digitalsg_DCI_4K.dpx) |

## CG charts

CG charts use scene-linear **ACEScg**, **ACES2065-1**, and **Rec.709**. They have the same labels and patch values as the native families, with the actual CG gamut and Linear transfer identified. Float EXRs preserve negative RGB and HDR values. Add `--outputnolabels` when you need clean texture or lighting test data.

| Chart | Color space | Curve | DCI 2K (2048×1080) | DCI 4K (4096×2160) |
| --- | --- | --- | --- | --- |
| Stepchart | ACEScg (AP1 / D60) | Linear | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_ACEScg_Linear_stepchart_DCI_2K.exr) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_ACEScg_Linear_stepchart_DCI_4K.exr) |
| ColorChecker Classic | ACEScg (AP1 / D60) | Linear | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_ACEScg_Linear_classic_DCI_2K.exr) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_ACEScg_Linear_classic_DCI_4K.exr) |
| Digital SG | ACEScg (AP1 / D60) | Linear | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_ACEScg_Linear_digitalsg_DCI_2K.exr) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_ACEScg_Linear_digitalsg_DCI_4K.exr) |
| Stepchart | ACES2065-1 (AP0 / D60) | Linear | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_ACES2065-1_Linear_stepchart_DCI_2K.exr) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_ACES2065-1_Linear_stepchart_DCI_4K.exr) |
| ColorChecker Classic | ACES2065-1 (AP0 / D60) | Linear | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_ACES2065-1_Linear_classic_DCI_2K.exr) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_ACES2065-1_Linear_classic_DCI_4K.exr) |
| Digital SG | ACES2065-1 (AP0 / D60) | Linear | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_ACES2065-1_Linear_digitalsg_DCI_2K.exr) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_ACES2065-1_Linear_digitalsg_DCI_4K.exr) |
| Stepchart | Rec.709 / D65 | Linear | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_Linear_stepchart_DCI_2K.exr) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_Linear_stepchart_DCI_4K.exr) |
| ColorChecker Classic | Rec.709 / D65 | Linear | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_Linear_classic_DCI_2K.exr) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_Linear_classic_DCI_4K.exr) |
| Digital SG | Rec.709 / D65 | Linear | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_Linear_digitalsg_DCI_2K.exr) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_Rec709_Linear_digitalsg_DCI_4K.exr) |

## Bonus charts

Two useful reference assets for CG and image-pipeline testing:

| Chart | Encoding | Dimensions | Download |
| --- | --- | --- | --- |
| Focus / resolution chart | Linear Rec.709 / sRGB primaries, float EXR | 24,209 × 12,769 | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_cg_chart_linear.exr) |
| Focus / resolution chart | Linear Rec.709 / sRGB primaries, float EXR | DCI 4K (4096 × 2160) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_cg_chart_linear_DCI_4K.exr) |
| Focus / resolution chart | Linear Rec.709 / sRGB primaries, float EXR | DCI 2K (2048 × 1080) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_cg_chart_linear_DCI_2K.exr) |
| RGB color cube | Unencoded linear RGB values, float EXR | 1,089 × 33 (33³ samples) | [EXR](https://mikaelsundell.s3.eu-west-1.amazonaws.com/github/logctool/logctool_colorcube.exr) |

The focus / resolution chart uses linear Rec.709, with full-resolution, DCI 4K, and DCI 2K versions. The [editable vector source](resources/cgchart/cg-chart.ai) is included. The color cube lays out RGB values from 0 to 1 without a display transform or assigned primaries.

## Usage

```sh
# Native LogC3 / AWG3 at EI800 (the default).
./logctool --outputtype stepchart --outputfilename logc3.exr

# Native LogC4 / AWG4, with EI3200 identification.
./logctool --logc LogC4 --ei 3200 --outputtype classic --outputfilename logc4.exr

# Native LogC4 / AWG4 in 10-bit DPX.
./logctool --logc LogC4 --dataformat uint10 --outputtype digitalsg --outputfilename logc4.dpx

# Native scene-linear AWG4. Linear outputs require float EXR.
./logctool --logc LogC4 --outputlinear --outputfilename awg4_linear.exr

# Full gamut and encoding conversion, including Sony primaries.
./logctool --transform SonySLog3Cine --outputtype classic --outputfilename sony.exr

# Labeled CG reference, or add --outputnolabels for clean data.
./logctool --transform ACEScg --outputtype digitalsg --outputfilename acescg.exr

# Display-ready sRGB example.
./logctool --transform sRGB --dataformat uint8 --outputfilename example.png

./logctool --transforms
./logctool --help
```

| Flag | Meaning |
| --- | --- |
| `--logc LogC3\|LogC4` | Native family; default LogC3. |
| `--ei INTEGER` | Native ARRI EI; default 800. LogC4 encoding is EI independent. |
| `--transform NAME` | Select a complete output pair from the table below. Replaces the native family. |
| `--ocioconfig FILE` | Config for additional camera/CG outputs; defaults to the bundled ACES 2.0 / OCIO 2.5 Studio config. Native ARRI outputs do not use it. |
| `--outputtype TYPE` | `stepchart` (default), `classic`, or `digitalsg`. |
| `--outputlinear` | Select the native family’s scene-linear gamut. Cannot be combined with `--transform`. |
| `--outputnolabels` | Suppress all rendered labels. |
| `--dataformat FORMAT` | `float` (default), `uint8`, `uint10`, `uint16`, or `uint32`. |
| `--outputwidth W`, `--outputheight H` | Dimensions; defaults 1024×512. Minimum width 17, height 1. |
| `--outputfilename FILE` | Required chart destination. All scene-linear outputs require float `.exr`. |
| `--transforms` | List complete chart pairs and their config names. |
| `--outputfalsecolorcubefile FILE` | Also generate a scene-luminance false-color diagnostic cube. |
| `--outputstopscubefile FILE` | Also generate an exposure-stop diagnostic cube. |
| `--outputcolorcubefile FILE` | Also generate a 33³ RGB lattice as a float EXR. |
| `-v` | Verbose output. |

## Supported output pairs

`--transform` selects an output directly. EI is meaningful only for native ARRI outputs and is omitted from additional camera/CG chart metadata and labels.

| Name | Output gamut | Transfer | OCIO name for interoperability |
| --- | --- | --- | --- |
| `LogC3` | AWG3 | LogC3 | ARRI LogC3 (EI800) |
| `LogC4` | AWG4 | LogC4 | ARRI LogC4 |
| `AWG3Linear` | AWG3 | Linear | Linear ARRI Wide Gamut 3 |
| `AWG4Linear` | AWG4 | Linear | Linear ARRI Wide Gamut 4 |
| `CanonLog2` | Cinema Gamut D55 | Canon Log2 | CanonLog2 CinemaGamut D55 |
| `CanonLog3` | Cinema Gamut D55 | Canon Log3 | CanonLog3 CinemaGamut D55 |
| `SonySLog3` | S-Gamut3 | S-Log3 | S-Log3 S-Gamut3 |
| `SonySLog3Cine` | S-Gamut3.Cine | S-Log3 | S-Log3 S-Gamut3.Cine |
| `REDLog3G10` | REDWideGamutRGB | Log3G10 | Log3G10 REDWideGamutRGB |
| `Rec709` | Rec.709 | Rec.709 | Camera Rec.709 |
| `sRGB` | Rec.709 | sRGB | sRGB Encoded Rec.709 (sRGB) |
| `ACEScg` | ACEScg (AP1 / D60) | Linear | ACEScg |
| `ACES2065-1` | ACES2065-1 (AP0 / D60) | Linear | ACES2065-1 |
| `Rec709Linear` | Rec.709 / D65 | Linear | Linear Rec.709 (sRGB) |

LogC3, LogC4, AWG3Linear, and AWG4Linear use native matrices and analytic curves. The OCIO names above identify equivalent interchange spaces; they are not used to generate native ARRI charts. The config’s named LogC3 encoding describes EI800 only. A non-EI800 native LogC3 file records its actual EI and transfer separately instead of claiming the config’s EI800 name. Additional camera and CG outputs use full OCIO conversions from linear AWG3. A custom config must provide the named spaces needed by those selected outputs.

## Batch generation

Build first, then run from the executable directory:

```sh
/path/to/logctool/scripts/logccharts.sh
/path/to/logctool/scripts/readmecharts.sh
/path/to/logctool/scripts/bonuscharts.sh
```

`logccharts.sh` generates **138 labeled data charts**: all three chart types at DCI 2K and 4K, native EI800 LogC3/LogC4 plus their linear gamuts, seven additional OCIO camera/Rec.709 pairs, and three CG outputs. All encoded charts, including LogC4, get float EXR and 10-bit DPX. Linear charts get float EXR only. `readmecharts.sh` generates three 2K sRGB PNG examples. `bonuscharts.sh` generates the full-resolution, 4K, and 2K focus-chart EXRs, and the color cube EXR; it requires `oiiotool` on `PATH` or set through `OIIOTOOL`.

To refresh the images checked into this README, run from the repository root:

```sh
LOGCTOOL=./build/Release/logctool OUTPUT_DIR=./images bash scripts/readmecharts.sh

# Generate bonus downloads.
LOGCTOOL=./build/Release/logctool OUTPUT_DIR=./build/bonus bash scripts/bonuscharts.sh
```

All three scripts accept `LOGCTOOL=/path/to/logctool` and `OUTPUT_DIR=/path/to/charts`. Shell arrays preserve filenames with spaces. Download tables use the same filenames; the test suite checks the full batch manifest.

## Metadata and range

EXR metadata records RGB chromaticities, actual gamut, transfer, chart encoding, description, and native/OCIO processing. Native ARRI charts also record EI. `oiio:ColorSpace` identifies the complete supported config space where an exact named encoding exists. DPX uses user-defined colorimetry and an appropriate transfer tag; assign the indicated gamut and curve explicitly when importing. sRGB DPX uses a user-defined transfer tag and records its encoding in `ImageDescription`.

Native RGB↔XYZ conversion matrices exist only for AWG3 and AWG4. The other gamut definitions supply chromaticity metadata and diagnostic luminance weights; their color conversions use OCIO.

Every chart is processed in floating point. Float outputs preserve the selected transform’s negative and HDR range; unsigned formats saturate to 0–1 during writing. Encoded chart values outside the nominal signal range are useful for evaluation and are not silently clipped in EXR. These are synthetic reference charts, not simulations of sensor clipping, noise, or EI-dependent camera latitude.

## Diagnostic cubes

```sh
./logctool --logc LogC4 --outputfilename logc4.exr \
  --outputstopscubefile logc4_stops.cube \
  --outputfalsecolorcubefile logc4_falsecolor.cube \
  --outputcolorcubefile colorcube.exr
```

Diagnostic `.cube` exports visualize exposure bands in the selected output encoding. A 33³ grid samples RGB 0–1 in the selected output encoding. Exposure bands decode to scene-linear light and use that output gamut’s luminance coefficients. Diagnostic colors are linear Rec.709. HDR values outside the cube domain and sharp band boundaries remain limitations of these sampled diagnostic files. The RGB lattice EXR is unencoded numerical test data, not a camera or CG chart.

## Building

Dependencies: CMake 3.23+, a C++14 compiler, Imath, OpenImageIO, OpenColorIO 2.5+, and Boost headers. Python 3 and `oiiotool` enable CLI/chart integration tests; `ociocheck` enables config validation.

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/dependencies -GXcode
cmake --build build --config Release -j 8
ctest --test-dir build -C Release --output-on-failure
```

Fonts and resources are copied beside the executable and installed into `bin` alongside it. The bundled config and its license are documented in [resources/configs/README.md](resources/configs/README.md).

## Verification

The tests cover all supported native EIs, LogC4 toe/negative/HDR handling, EI independence, native-versus-OCIO encoding, native chart generation without a config, complete gamut/curve pairs, independent published gamut matrices and inverse round trips, scene luminance, pixel values, chart labels and metadata, file precision, sRGB previews, diagnostic exports, input validation, and all 145 batch filenames. See [tests/README.md](tests/README.md).

## Project and resources

- [Project and releases](https://github.com/mikaelsundell/logctool)
- [Issues](https://github.com/mikaelsundell/logctool/issues)
- [Related colortool project](https://github.com/mikaelsundell/colortool)
- [ALEXA 35 EI settings (user manual, section 9.4)](https://www.arri.com/resource/blob/389818/48d2bda8601cfe36f7e90df39b869e69/alexa-35-user-manual-sup-2-2-0-data.pdf)
- [ARRI LogC information](https://www.arri.com/en/learn/image-science/log-c)
- [ARRI LogC4 specification](https://www.arri.com/resource/blob/278790/f3318e8c9c65617d8c5ca3f8b3e32051/2023-05-arri-logc4-specification-data.pdf)
- [ARRI LogC3 specification](https://github.com/mikaelsundell/utilities/blob/master/whitepapers/arri/11-06-30_Alexa_LogC_Curve.pdf)
- [ColorChecker Classic reference data](https://xritephoto.com/documents/literature/en/ColorData-1p_EN.pdf)
- [Digital SG reference data](https://my-classic.xrite.com/documents/apps/public/digital_colorchecker_sg_l_a_b.txt)

## License

### Code
This project’s source code is licensed under the BSD 3-Clause License.

### Third-Party Dependencies

- **OpenImageIO**  
  © Contributors to the OpenImageIO project  
  Licensed under the BSD 3-Clause License  
  https://github.com/OpenImageIO/oiio

- **OpenColorIO and bundled ACES studio config**
  © Academy Software Foundation  
  Licensed under the BSD 3-Clause License  
  https://github.com/AcademySoftwareFoundation/OpenColorIO

- **OpenEXR**  
  © Academy Software Foundation  
  Licensed under the BSD 3-Clause License  
  https://github.com/AcademySoftwareFoundation/openexr

### Data & Resources

- **ARRI LogC**  
  © ARRI AG. All rights reserved.  
  Used for testing and validation purposes.

- **X-Rite ColorChecker**  
  © X-Rite Incorporated. All rights reserved.  
  Used for testing and validation purposes.

- **Roboto Font**  
  © Google / Christian Robertson  
  Licensed under the Apache License 2.0  
  https://fonts.google.com/specimen/Roboto

### Note
Users are responsible for complying with the licenses of third-party libraries, datasets, specifications, and resources when using or distributing this software.
