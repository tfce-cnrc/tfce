# matsys_controls: converted from the VPC project 'matsys_controls'.

matsys_controls_sources = files(
	# vgui2/matsys_controls
	'assetpicker.cpp',
	'baseassetpicker.cpp',
	'colorpickerpanel.cpp',
	'curveeditorpanel.cpp',
	'gamefiletreeview.cpp',
	'manipulator.cpp',
	'matsyscontrols.cpp',
	'mdlpanel.cpp',
	'mdlpicker.cpp',
	'mdlsequencepicker.cpp',
	'picker.cpp',
	'potterywheelpanel.cpp',
	'proceduraltexturepanel.cpp',
	'QCGenerator.cpp',
	'sequencepicker.cpp',
	'tgapreviewpanel.cpp',
	'vmtpicker.cpp',
	'vmtpreviewpanel.cpp',
	'vtfpicker.cpp',
	'vtfpreviewpanel.cpp',
	'vmtpanel.cpp',
)

matsys_controls_inc = [
	freetype_inc,
	include_directories('../../common', '../../public', '../../public/tier0', '../../public/tier1'),
	sdl2_inc,
]

matsys_controls_args = [
] + post_define_args

matsys_controls_lib = static_library('matsys_controls', matsys_controls_sources,
	include_directories: matsys_controls_inc,
	cpp_args: matsys_controls_args,
	gnu_symbol_visibility: 'hidden',
	implicit_include_directories: false,
)
# Linked by path so it keeps its place among the other libraries; with
# link_with Meson would put it first. Users list matsys_controls_lib in link_depends.
matsys_controls_dep = declare_dependency(link_args: matsys_controls_lib.full_path())
