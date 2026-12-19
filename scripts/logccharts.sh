#!/bin/bash
set -euo pipefail

# Run from the executable directory. Override LOGCTOOL/OUTPUT_DIR as needed.
logctool="${LOGCTOOL:-./logctool}"
output_dir="${OUTPUT_DIR:-.}"
mkdir -p "$output_dir"
formats=("DCI_2K:2048:1080" "DCI_4K:4096:2160")
types=(stepchart classic digitalsg)
# Complete gamut/curve pairs; no AWG3 + alternative gamma variants.
encodings=(LogC3 LogC4 AWG3Linear AWG4Linear CanonLog2 CanonLog3 SonySLog3 SonySLog3Cine REDLog3G10 Rec709 sRGB ACEScg ACES2065-1 Rec709Linear)
for format in "${formats[@]}"; do
    IFS=: read -r size width height <<< "$format"
    for encoding in "${encodings[@]}"; do
        case "$encoding" in
            LogC3|AWG3Linear) stem=AWG3; native=LogC3 ;;
            LogC4|AWG4Linear) stem=AWG4; native=LogC4 ;;
            CanonLog2|CanonLog3) stem=CinemaGamutD55; native= ;;
            SonySLog3) stem=SGamut3; native= ;;
            SonySLog3Cine) stem=SGamut3Cine; native= ;;
            REDLog3G10) stem=REDWideGamutRGB; native= ;;
            Rec709|sRGB|Rec709Linear) stem=Rec709; native= ;;
            *) stem="$encoding"; native= ;;
        esac
        options=(--ei 800)
        suffix="${stem}_${encoding}"
        case "$encoding" in
            *Linear|ACEScg|ACES2065-1) suffix="${stem}_Linear" ;;
        esac
        if [[ -n "$native" ]]; then
            options+=(--logc "$native")
            suffix="${suffix}_EI800"
        else
            options+=(--transform "$encoding")
        fi
        case "$encoding" in
            *Linear|ACEScg|ACES2065-1) storage=(float:exr); [[ -z "$native" ]] || options+=(--outputlinear) ;;
            *) storage=(float:exr uint10:dpx) ;;
        esac
        for type in "${types[@]}"; do
            for item in "${storage[@]}"; do
                IFS=: read -r precision extension <<< "$item"
                filename="$output_dir/logctool_${suffix}_${type}_${size}.${extension}"
                command=("$logctool" "${options[@]}" --dataformat "$precision" --outputwidth "$width"
                    --outputheight "$height" --outputtype "$type" --outputfilename "$filename")
                printf 'Creating %s\n' "$filename"
                "${command[@]}"
            done
        done
    done
done
