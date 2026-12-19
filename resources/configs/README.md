# Bundled OCIO config

`studio-config-v4.0.0_aces-v2.0_ocio-v2.5.ocio` was copied from
Flipman's `sources/flipmansdk/resources/configs` directory, together with its
BSD 3-Clause `LICENSE`. It is the OpenColorIO ACES Studio Config v4.0.0
(ACES 2.0, OCIO 2.5).

The bundled copy has one metadata-only correction: the unregistered Display P3
HDR interop ID `srgbe_p3d65_display` is omitted so OCIO 2.5's
`ociocheck` accepts it. The aliases and
color processing transforms are unchanged.

Logctool uses complete named scene-referred color spaces for additional camera,
CG, and encoded Rec.709 charts. Native ARRI outputs (AWG3/AWG4, linear or LogC3/LogC4) use logctool’s own
RGB↔XYZ matrices and analytic curves without loading this config. No chart uses
a curve-only named transform, display view, or ACES rendering transform.
