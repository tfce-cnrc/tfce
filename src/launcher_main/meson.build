# tfce_linux64 / tfce_win64.exe: the mod launcher executable.

launcher_name = is_windows ? 'tfce_win64' : 'tfce_linux64'

launcher_sources = files(
	# launcher_main
	'main.cpp',
)

if is_windows
	# The icon. rc looks up resource.h and res/tfce.ico through the include path.
	launcher_sources += import('windows').compile_resources('launcher_main_tfce.rc',
		include_directories: include_directories('.'),
	)
endif

launcher_inc = [
	freetype_inc,
	include_directories('../common', '../public', '../public/tier0', '../public/tier1'),
	sdl2_inc,
]

launcher_args = [
	'-DEXENAME=' + launcher_name,
	'-DMOD_LAUNCHER',
	'-DMOD_APPID=243750',
] + post_define_args

launcher_exe = executable(launcher_name, launcher_sources,
	include_directories: launcher_inc,
	cpp_args: launcher_args,
	gnu_symbol_visibility: 'hidden',
	implicit_include_directories: false,
	win_subsystem: 'windows',
	dependencies: [
		sdl2_dep,
	],
	install: true,
	install_dir: game_dir,
)
