# mod_tf_linux64: converted from the VPC project 'launcher_main_mod_tf'.

launcher_sources = files(
	# launcher_main
	'main.cpp',
)

launcher_inc = [
	freetype_inc,
	include_directories('../common', '../public', '../public/tier0', '../public/tier1'),
	sdl2_inc,
]

launcher_args = [
	'-DEXENAME=mod_tf_linux64',
	'-DMOD_LAUNCHER',
	'-DMOD_APPID=243750',
] + post_define_args

launcher_exe = executable('mod_tf_linux64', launcher_sources,
	include_directories: launcher_inc,
	cpp_args: launcher_args,
	gnu_symbol_visibility: 'hidden',
	implicit_include_directories: false,
	dependencies: [
		sdl2_dep,
	],
	install: true,
	install_dir: game_dir,
)
