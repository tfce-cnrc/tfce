# game_shader_generic_example.so / .dll: example shader DLL.

game_shader_generic_example_sources = files(
	# public/tier0
	'../../public/tier0/memoverride.cpp',

	# materialsystem/stdshaders
	'BaseVSShader.cpp',
	'example_model_dx9.cpp',
	'example_model_dx9_helper.cpp',
	'sdk_bloom.cpp',
	'sdk_screenspace_general.cpp',
)

game_shader_generic_example_inc = [
	freetype_inc,
	include_directories('../../common', '../../public', '../../public/tier0', '../../public/tier1'),
	sdl2_inc,
	include_directories('include'),
]

game_shader_generic_example_args = [
	'-DDLLNAME=game_shader_generic_example',
	'-DSTDSHADER_DX9_DLL_EXPORT',
	'-DFAST_MATERIALVAR_ACCESS',
	'-DGAME_SHADER_DLL',
] + post_define_args
if is_windows
	game_shader_generic_example_args += '-DUSE_ACTUAL_DX'
endif

game_shader_generic_example_module = shared_module('game_shader_generic_example', game_shader_generic_example_sources,
	include_directories: game_shader_generic_example_inc,
	cpp_args: game_shader_generic_example_args,
	gnu_symbol_visibility: 'hidden',
	implicit_include_directories: false,
	# Order matters: tier0 must precede tier1, whose pathmatch.cpp
	# also defines the filesystem wrappers that tier0 exports.
	dependencies: [
		tier0_dep,
		tier1_dep,
		vstdlib_dep,
		mathlib_dep,
		prebuilt['shaderlib'],
		prebuilt['tier2'],
	],
	link_args: shlib_link_args,
	link_depends: [version_script, tier1_lib, mathlib_lib],
	name_prefix: '',
	install: true,
	install_dir: mod_bin_dir,
)
