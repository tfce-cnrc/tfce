#!/usr/bin/env python3

from pathlib import Path
import tempfile

import ffmpeg
from sourcepp import vtfpp
VTF = vtfpp.VTF


script_dir = Path(__file__).resolve().parent
repo_dir = script_dir.parent
misc_dir = repo_dir/'misc'
game_dir = repo_dir/'game'/'tfce'

svg_suffix = '.ink.svg'

icon_sm = misc_dir/('icon_sm'+svg_suffix)
icon_med = misc_dir/('icon_med'+svg_suffix)
logo_wordmark = misc_dir/('wordmark'+svg_suffix)

icon_steam_out = game_dir/'icon_big.tga'
icon_win_linux_out = game_dir/'resource'/'game-icon.bmp'
logo_wordmark_out = game_dir/'materials'/'logo'/'new_tf2_logo.vtf'


# Steam icon (32x32)
stream_icon_steam = ffmpeg.input(icon_sm.as_posix()) \
    .output(icon_steam_out.as_posix(), rle=0) \
    .overwrite_output()
stream_icon_steam.run()

# Window icon (128x128)
stream_icon_win_linux_out = ffmpeg.input(icon_med.as_posix()) \
    .output(icon_win_linux_out.as_posix()) \
    .overwrite_output()
stream_icon_win_linux_out.run()

# Vector to VTF
with tempfile.NamedTemporaryFile(suffix='.png') as tmpf:
    stream_wordmark = ffmpeg.input(logo_wordmark.as_posix()) \
        .output(tmpf.name, vcodec='png') \
        .overwrite_output()
    stream_wordmark.run()

    opts = VTF.CreationOptions()
    opts.version = 4
    opts.output_format = vtfpp.ImageFormat.DXT5
    opts.flags = VTF.Flags.V0_NO_LOD.value | VTF.Flags.V4_SRGB.value
    opts.compute_mips = False

    if not VTF.create_from_file_and_bake(tmpf.name, logo_wordmark_out.as_posix(), opts):
        exit(1)
