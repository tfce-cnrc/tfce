# serverplugin_empty: converted from the VPC project 'server_plugin_empty'.

serverplugin_empty_sources = files(
	# public/tier0
	'../../public/tier0/memoverride.cpp',

	# utils/serverplugin_sample
	'serverplugin_bot.cpp',
	'serverplugin_empty.cpp',
)

serverplugin_empty_inc = [
	freetype_inc,
	include_directories('../../common', '../../public', '../../public/tier0', '../../public/tier1'),
	sdl2_inc,
	include_directories('../../game/server', '../../game/shared'),
]

serverplugin_empty_args = [
	'-DDLLNAME=serverplugin_empty',
	'-Dserverplugin_emptyONLY',
	'-D_MBCS',
] + post_define_args

serverplugin_empty_module = shared_module('serverplugin_empty', serverplugin_empty_sources,
	include_directories: serverplugin_empty_inc,
	cpp_args: serverplugin_empty_args,
	gnu_symbol_visibility: 'hidden',
	implicit_include_directories: false,
	# Same order as VPC: tier0 must precede tier1, whose pathmatch.cpp
	# also defines the filesystem wrappers that tier0 exports.
	dependencies: [
		tier0_dep,
		tier1_dep,
		vstdlib_dep,
		mathlib_dep,
		prebuilt['tier2'],
	],
	link_args: shlib_link_args,
	link_depends: [version_script, tier1_lib, mathlib_lib],
	name_prefix: '',
	install: true,
	install_dir: game_bin_dir,
)
