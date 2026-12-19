#!/bin/bash
set -euo pipefail

# Display-ready sRGB examples, generated through the same complete OCIO pair.
# Camera and CG download charts retain their actual encoding and labels.
logctool="${LOGCTOOL:-./logctool}"
output_dir="${OUTPUT_DIR:-.}"
mkdir -p "$output_dir"
for type in stepchart classic digitalsg; do
    "$logctool" --transform sRGB --dataformat uint8 --outputwidth 2048 --outputheight 1080 \
        --outputtype "$type" --outputfilename "$output_dir/logctool_Rec709_sRGB_${type}_DCI_2K.png"
done
