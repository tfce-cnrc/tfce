# mathlib: converted from the VPC project 'mathlib'.

mathlib_sources = files(
	# mathlib
	'color_conversion.cpp',
	'halton.cpp',
	'lightdesc.cpp',
	'mathlib_base.cpp',
	'powsse.cpp',
	'sparse_convolution_noise.cpp',
	'sseconst.cpp',
	'sse.cpp',
	'ssenoise.cpp',
	'3dnow.cpp',
	'anorms.cpp',
	'bumpvects.cpp',
	'IceKey.cpp',
	'imagequant.cpp',
	'polyhedron.cpp',
	'quantize.cpp',
	'randsse.cpp',
	'spherical.cpp',
	'simdvectormatrix.cpp',
	'vector.cpp',
	'vmatrix.cpp',
	'almostequal.cpp',
)

mathlib_inc = [
	freetype_inc,
	include_directories('../common', '../public', '../public/tier0', '../public/tier1'),
	sdl2_inc,
	include_directories('../public/mathlib'),
]

mathlib_args = [
	'-DMATHLIB_LIB',
] + post_define_args

mathlib_lib = static_library('mathlib', mathlib_sources,
	include_directories: mathlib_inc,
	cpp_args: mathlib_args,
	gnu_symbol_visibility: 'hidden',
	implicit_include_directories: false,
)
# Linked by path so it keeps its place among the other libraries; with
# link_with Meson would put it first. Users list mathlib_lib in link_depends.
mathlib_dep = declare_dependency(link_args: mathlib_lib.full_path())
