#!/bin/bash
set -euo pipefail

# Run from the executable directory; source assets are located relative to this script.
script_dir="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
source_dir="$(cd -- "$script_dir/.." && pwd)"
logctool="${LOGCTOOL:-./logctool}"
oiiotool="${OIIOTOOL:-oiiotool}"
output_dir="${OUTPUT_DIR:-.}"
source_chart="${CG_CHART_SOURCE:-$source_dir/resources/cgchart/cg-chart.exr}"
input_space="${CG_CHART_INPUTSPACE:-Linear Rec.709 (sRGB)}"
config="${OCIO_CONFIG:-$source_dir/resources/configs/studio-config-v4.0.0_aces-v2.0_ocio-v2.5.ocio}"
mkdir -p "$output_dir"

# Preserve the linear master resolution and alpha; resize derivatives in linear light.
# CG_CHART_SOURCE and CG_CHART_INPUTSPACE may select an alternate source encoding.
"$oiiotool" --threads 2 --cache 256 --colorconfig "$config" -i:now=1:type=float "$source_chart" \
    --colorconvert:unpremult=1 "$input_space" "Linear Rec.709 (sRGB)" \
    --attrib logctool:ColorSpace "Rec.709" --attrib logctool:TransferFunction "Linear" \
    -d float --compression zip -o "$output_dir/logctool_cg_chart_linear.exr" \
    --resize:filter=box 4096x2160 -o "$output_dir/logctool_cg_chart_linear_DCI_4K.exr" \
    --resize:filter=box 2048x1080 -o "$output_dir/logctool_cg_chart_linear_DCI_2K.exr"

# The RGB lattice is numerical 0–1 data with no assigned gamut.
temporary_dir="$(mktemp -d "${TMPDIR:-/tmp}/logctool-bonus.XXXXXX")"
trap 'rm -rf -- "$temporary_dir"' EXIT
"$logctool" --outputwidth 17 --outputheight 1 --outputnolabels \
    --outputfilename "$temporary_dir/reference.exr" \
    --outputcolorcubefile "$output_dir/logctool_colorcube.exr"
