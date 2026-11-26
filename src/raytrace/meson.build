# raytrace: converted from the VPC project 'raytrace'.

raytrace_sources = files(
	# raytrace
	'raytrace.cpp',
	'trace2.cpp',
	'trace3.cpp',
)

raytrace_inc = [
	freetype_inc,
	include_directories('../common', '../public', '../public/tier0', '../public/tier1'),
	sdl2_inc,
	include_directories('../utils/common'),
]

raytrace_args = [
] + post_define_args

raytrace_lib = static_library('raytrace', raytrace_sources,
	include_directories: raytrace_inc,
	cpp_args: raytrace_args,
	gnu_symbol_visibility: 'hidden',
	implicit_include_directories: false,
)
# Linked by path so it keeps its place among the other libraries; with
# link_with Meson would put it first. Users list raytrace_lib in link_depends.
raytrace_dep = declare_dependency(link_args: raytrace_lib.full_path())
