#!/usr/bin/bash

script_dir="$(dirname -- $(readlink -f -- "$0"))"
project_root=${script_dir}

# Create game icon for Steam
icon_name="icon"
ffmpeg -n \
    -i "${project_root}/misc/${icon_name}.ink.svg" \
    -vf "scale=32:32" \
    -rle 0 \
    "${project_root}/game/tfce/${icon_name}_big.tga"
