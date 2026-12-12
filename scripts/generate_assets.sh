#!/usr/bin/bash

# WIP script for generating asset files for packaging and release

script_dir="$(dirname -- $(readlink -f -- "$0"))"
project_root=$(readlink -f "${script_dir}/..")
tmp_dir=$(mktemp -d)
game_dir="${project_root}/game/tfce"

# Game icon for Steam
icon_name="icon"
ffmpeg -n \
	-i "${project_root}/misc/${icon_name}.ink.svg" \
	-vf "scale=32:32" \
	-rle 0 \
	"${game_dir}/${icon_name}_big.tga"

# Game logo/wordmark
wordmark_name="wordmark"
ffmpeg -n \
	-i "${project_root}/misc/${wordmark_name}.ink.svg" \
	"${tmp_dir}/${wordmark_name}.png"

# FIXME: Fix the command invocation for public release or CI
./tools/mtf/maretf create "${tmp_dir}/${wordmark_name}.png" \
	--version 7.4 \
	--format DXT5 \
	--flag NO_LOD \
	--srgb \
	--no-mips \
	-o "${game_dir}/materials/logo/new_tf2_logo.vtf"
