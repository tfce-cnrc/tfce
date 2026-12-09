# tier1: static library of core utilities.

tier1_sources = files(
	# tier1
	'bitbuf.cpp',
	'newbitbuf.cpp',
	'byteswap.cpp',
	'characterset.cpp',
	'checksum_crc.cpp',
	'checksum_md5.cpp',
	'checksum_sha1.cpp',
	'commandbuffer.cpp',
	'convar.cpp',
	'datamanager.cpp',
	'diff.cpp',
	'exprevaluator.cpp',
	'generichash.cpp',
	'ilocalize.cpp',
	'interface.cpp',
	'KeyValues.cpp',
	'keyvaluesjson.cpp',
	'kvpacker.cpp',
	'lzmaDecoder.cpp',
	'mempool.cpp',
	'memstack.cpp',
	'NetAdr.cpp',
	'splitstring.cpp',
	'rangecheckedvar.cpp',
	'reliabletimer.cpp',
	'stringpool.cpp',
	'strtools.cpp',
	'strtools_unicode.cpp',
	'tier1.cpp',
	'tokenreader.cpp',
	'sparsematrix.cpp',
	'uniqueid.cpp',
	'utlbuffer.cpp',
	'utlbufferutil.cpp',
	'utlstring.cpp',
	'utlsymbol.cpp',
	'utlbinaryblock.cpp',
	'snappy.cpp',
	'snappy-sinksource.cpp',
	'snappy-stubs-internal.cpp',

	# utils/lzma/C
	'../utils/lzma/C/LzmaDec.c',
)

if is_windows
	tier1_sources += files('processor_detect.cpp')
else
	tier1_sources += files('processor_detect_linux.cpp', 'qsort_s.cpp', 'pathmatch.cpp')
endif

tier1_inc = [
	freetype_inc,
	include_directories('../common', '../public', '../public/tier0', '../public/tier1'),
	sdl2_inc,
]

tier1_args = [
	'-DTIER1_STATIC_LIB',
] + post_define_args

tier1_lib = static_library('tier1', tier1_sources,
	include_directories: tier1_inc,
	c_args: tier1_args,
	cpp_args: tier1_args,
	gnu_symbol_visibility: 'hidden',
	implicit_include_directories: false,
)
# Linked by path so it keeps its place among the other libraries; with
# link_with Meson would put it first. Users list tier1_lib in link_depends.
tier1_dep = declare_dependency(link_args: tier1_lib.full_path())
