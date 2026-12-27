# Meson build for the Linux and Windows game binaries.
#
# Linux: configure and build inside the Steam Runtime 3 (Sniper) SDK, as ./buildmeson does:
#   CC=x86_64-linux-gnu-gcc CXX=x86_64-linux-gnu-g++ meson setup _meson_/debug-lite -Dsdk_config=debug-lite
#   meson compile -C _meson_/debug-lite
#   meson install -C _meson_/debug-lite    # copies binaries into ../game
#
# Windows: from an x64 Visual Studio developer prompt, with the MSVC compiler:
#   meson setup _meson_/debug-lite --native-file windows.ini -Dsdk_config=debug-lite
#   meson compile -C _meson_/debug-lite
#   meson install -C _meson_/debug-lite
#
# -Dsdk_config also takes debug, or release for an optimized build without
# debug info.
#
# The compiler and linker flags carry over the ones Valve's VPC generator used.
# Meson's own defaults are switched off below so the flags stay under this
# file's control.

project('source-sdk-2013-tf', 'c', 'cpp',
	meson_version: '>=1.0.0',
	default_options: [
		'buildtype=plain',
		'cpp_std=c++17',
		'warning_level=0',
		'b_asneeded=false',
		'b_lundef=false',
		'b_pch=true',
		'b_staticpic=true',
	],
)

fs = import('fs')
cxx = meson.get_compiler('cpp')

is_windows = host_machine.system() == 'windows'
if is_windows and cxx.get_argument_syntax() != 'msvc'
	error('Windows builds need the MSVC compiler (cl.exe), which the prebuilt libraries were built with.')
endif
# windows.ini sets these; Meson's defaults would build with /permissive- and /EHsc.
if is_windows and (get_option('cpp_std') != 'vc++17' or get_option('cpp_eh') != 'none' or get_option('b_vscrt') != 'none')
	error('Configure Windows builds with --native-file windows.ini.')
endif

src_root = meson.current_source_dir()
game_dir = get_option('game_dir') != '' ? get_option('game_dir') : fs.parent(src_root) / 'game'
plat_dir = is_windows ? 'x64' : 'linux64'
mod_bin_dir = game_dir / 'tfce' / 'bin' / plat_dir
game_bin_dir = game_dir / 'bin' / plat_dir
version_script = is_windows ? [] : files('devtools/version_script.linux.txt')

#
# Compiler flags
#

# release is debug-lite without debug info.
sdk_config = get_option('sdk_config')

# Defines every project receives on both platforms.
shared_defines = [
	'-DSOURCESDK', '-DSOURCE_HAS_FREETYPE', '-DPLATFORM_64BITS', '-DDEV_BUILD', '-DFRAME_POINTER_OMISSION_DISABLED',
]

if is_windows # Windows (MSVC)

# Settings from VPC's source_win32_base, source_dll_win32_* and source_lib_win32_*.
# Like the prebuilt libraries, everything links the static CRT.
if sdk_config == 'debug'
	opt_args = ['/Od', '/RTC1', '/MTd', '/Z7']
	config_defines = ['-DDEBUG', '-D_DEBUG', '-D_SCL_SECURE_NO_WARNINGS']
else
	opt_args = ['/O2', '/Ob2', '/Oi', '/Ot', '/Oy-', '/GF', '/Gy', '/MT']
	# /Z7 keeps debug info in the objects, so parallel compiles share no PDB.
	opt_args += sdk_config == 'release' ? [] : ['/Z7', '/Zo']
	config_defines = [
		'-DNDEBUG',
		'-D_ALLOW_RUNTIME_LIBRARY_MISMATCH', '-D_ALLOW_ITERATOR_DEBUG_LEVEL_MISMATCH', '-D_ALLOW_MSC_VER_MISMATCH',
	]
endif

common_args = [
	opt_args,
	'/fp:fast', '/GR', '/Gw', '/Zc:forScope', '/Zc:inline', '/Zc:threadSafeInit-', '/Zc:__cplusplus',
	'/FC', '/Zm200', '/W4', '/Wv:18',
	'/wd4316', '/wd5033', '/wd5054', '/wd5055', '/wd4577', '/wd4091', '/wd4355', '/wd4267', '/wd4101',
	shared_defines, config_defines,
	'-DWIN32', '-D_WIN32', '-DWIN64', '-D_WIN64', '-D_WINDOWS', '-D_MBCS', '-DVPC',
	'-DCOMPILER_MSVC', '-DCOMPILER_MSVC64', '-D_DLL_EXT=.dll',
	'-D_CRT_SECURE_NO_DEPRECATE', '-D_CRT_NONSTDC_NO_DEPRECATE',
]
cpp_only_args = []

else # Linux (GCC)

if sdk_config == 'debug'
	opt_args = ['-O0', '-ggdb3', '-fvar-tracking-assignments', '-fno-delete-null-pointer-checks']
	config_defines = ['-DDEBUG', '-D_DEBUG']
else
	opt_args = [
		'-O2', '-fno-strict-aliasing', '-ffast-math', '-fno-omit-frame-pointer',
		'-fno-delete-null-pointer-checks', '-ftree-vectorize', '-fpredictive-commoning', '-funswitch-loops',
	]
	opt_args += sdk_config == 'release' ? ['-g0'] : ['-g', '-fvar-tracking-assignments']
	config_defines = ['-DNDEBUG']
endif

# The prebuilt static libraries carry their own debug info, so release
# also has the linker drop it.
debug_link_args = sdk_config == 'release' ? ['-Wl,--strip-debug'] : []

common_args = [
	opt_args,
	'-march=nocona', '-march=core2',
	'-Wall', '-Wno-multichar', '-Wno-write-strings', '-Wno-unused-variable', '-Wno-unused-function',
	'-Winvalid-pch', '-Wswitch', '-Wno-sign-compare', '-Wno-nonnull-compare', '-Wno-ignored-attributes',
	'-Wno-misleading-indentation', '-Wno-unused-but-set-variable', '-Wno-unused-local-typedefs',
	'-Wno-switch', '-Wno-parentheses', '-Wno-unknown-pragmas', '-Wno-unused-parameter', '-Wno-unused-value',
	'-Wno-comment', '-Wno-float-equal', '-Werror=return-type', '-Wformat', '-Wformat-security',
	'-fpch-preprocess',
	'-DVPROF_LEVEL=1', '-DGNUC', '-DNO_HOOK_MALLOC', '-D_FILE_OFFSET_BITS=64',
	'-fPIC', '-pipe', '-fdiagnostics-show-option', # b_colorout adds -fdiagnostics-color=always
	# Platform defines every project receives. Meson mistakes the two ending
	# in ".so" for libraries and wraps them in -Wl,--start-group/--end-group in
	# compile commands, where the compiler ignores those linker flags.
	shared_defines, config_defines,
	'-DGNUC', '-DPOSIX', '-DCOMPILER_GCC', '-D_DLL_EXT=.so', '-D_LINUX', '-DLINUX',
	'-D_POSIX', '-DBINK_VIDEO', '-DGL_GLEXT_PROTOTYPES', '-DDX_TO_GL_ABSTRACTION', '-DUSE_SDL',
	'-D_DLL_PREFIX=lib', '-D_EXTERNAL_DLL_EXT=.so', '-D_LINUX=1',
	'-D_LINUXSTEAMRT64=1', '-D_POSIX=1', '-DLINUX=1', '-DLINUX64=1', '-DLINUXSTEAMRT64=1', '-DPOSIX=1',
]
cpp_only_args = [
	'-Wno-overloaded-virtual', '-Wno-placement-new', '-Wno-c++20-compat', '-Wno-mismatched-new-delete',
	'-Wno-class-memaccess', '-Wno-conversion-null', '-Wno-invalid-offsetof', '-Wno-reorder',
	# Catch unmarked switch fallthrough
	'-Wimplicit-fallthrough',
]
# Catch overrides that silently stopped matching their base. The many existing
# unmarked overrides would flood the output, so release leaves this out.
cpp_only_args += sdk_config == 'release' ? [] : ['-Wsuggest-override']

endif # is_windows

# tier1's one C file (LzmaDec.c) is built as C; VPC compiled it as C++. Its
# header declares the functions extern "C", so the symbols are the same.
add_project_arguments(common_args, language: ['c', 'cpp'])
add_project_arguments(cpp_only_args, language: 'cpp')

# These cancel the strncpy/sprintf/PROTECTED_THINGS_ENABLE poisoning that some
# targets define, which the POSIX builds have never used. Every target adds
# them last in its cpp_args so they come after its own defines.
post_define_args = ['-Usprintf', '-Ustrncpy', '-UPROTECTED_THINGS_ENABLE']

# For protoc's generated sources, whose warnings can't be fixed at the source.
no_suggest_override_args = is_windows ? [] : ['-Wno-suggest-override']

# Only the Linux headers (ToGL) use FreeType and SDL2.
freetype_inc = is_windows ? [] : include_directories('/usr/include/freetype2')
sdl2_inc = is_windows ? [] : include_directories('/usr/include/SDL2')

#
# Linker flags and libraries
#

if is_windows # Windows (MSVC)

# The system libraries every VPC project linked, plus those individual
# projects added: winmm (client, server, shaders), ws2_32 and wsock32
# (client replay, server econ), rpcrt4 (tier1) and version (shaders).
add_project_link_arguments(
	'/INCREMENTAL:NO', '/OPT:REF', '/OPT:NOICF', '/ignore:4221',
	'/NODEFAULTLIB:libc', '/NODEFAULTLIB:libcd',
	sdk_config == 'debug' ? ['/NODEFAULTLIB:libcmt', '/NODEFAULTLIB:libcpmt'] : ['/NODEFAULTLIB:libcmtd', '/NODEFAULTLIB:libcpmtd'],
	sdk_config == 'release' ? [] : ['/DEBUG:FULL'],
	'shell32.lib', 'user32.lib', 'advapi32.lib', 'gdi32.lib', 'comdlg32.lib', 'ole32.lib',
	'winmm.lib', 'ws2_32.lib', 'wsock32.lib', 'rpcrt4.lib', 'version.lib',
	language: 'cpp',
)
shlib_link_args = []

lib_public = src_root / 'lib' / 'public' / 'x64'
lib_common = src_root / 'lib' / 'common' / 'x64' / '2015' / 'release'
protobuf_crt = sdk_config == 'debug' ? 'debug' : 'release'
protobuf_bin = src_root / 'thirdparty' / 'protobuf-2.6.1' / 'bin' / 'win64' / '2015' / 'staticcrt' / protobuf_crt

tier0_dep = declare_dependency(link_args: lib_public / 'tier0.lib')
vstdlib_dep = declare_dependency(link_args: lib_public / 'vstdlib.lib')
steam_api_dep = declare_dependency(link_args: lib_public / 'steam_api64.lib')
protobuf_dep = declare_dependency(link_args: protobuf_bin / 'libprotobuf.lib')
rt_dep = declare_dependency()
z_dep = declare_dependency(link_args: lib_public / 'libz.lib')
sdl2_dep = declare_dependency()
dbus_dep = declare_dependency()
lib_ext = '.lib'

else # Linux (GCC)

# Redirect filesystem calls through tier0's path-case-insensitivity wrappers.
path_wrap_args = []
foreach fn : [
	'fopen', 'freopen', 'open', 'creat', 'access', '__xstat', 'stat', 'stat64', 'lstat', 'fopen64',
	'open64', 'opendir', 'chmod', 'chown', 'lchown', 'symlink', 'link', '__lxstat64', 'mknod', 'utimes',
	'unlink', 'rename', 'utime', '__xstat64', 'mount', 'mkfifo', 'mkdir', 'rmdir', 'scandir', 'realpath',
	'__lxstat',
]
	path_wrap_args += '-Wl,--wrap=' + fn
endforeach

# The optimization flags are also passed when linking, as the VPC build did.
add_project_link_arguments(
	opt_args, debug_link_args,
	'-Wl,--build-id', '-Wl,-z,noexecstack',
	path_wrap_args,
	'-static-libgcc',
	'-lm', '-ldl', '-lpthread', '-luuid',
	language: 'cpp',
)

shlib_link_args = [
	'-Wl,--no-undefined',
	'-Wl,--version-script=' + (src_root / 'devtools' / 'version_script.linux.txt'),
]

#
# Prebuilt and system libraries
#

lib_public = src_root / 'lib' / 'public' / 'linux64'
lib_common = src_root / 'lib' / 'common' / 'linux64'
lib_ext = '.a'

# libtier0.so and libvstdlib.so have no SONAME, so they must be linked with -l
# for DT_NEEDED to name the library instead of the path it was linked from.
tier0_dep = declare_dependency(link_args: ['-L' + lib_public, '-ltier0'])
vstdlib_dep = declare_dependency(link_args: ['-L' + lib_public, '-lvstdlib'])
steam_api_dep = declare_dependency(link_args: ['-L' + lib_public, '-lsteam_api'])
protobuf_dep = declare_dependency(link_args: src_root / 'thirdparty' / 'protobuf-2.6.1' / 'bin' / 'linux64' / 'libprotobuf.a')

rt_dep = cxx.find_library('rt')
z_dep = cxx.find_library('z')
sdl2_dep = cxx.find_library('SDL2')
dbus_dep = dependency('dbus-1')

endif # is_windows

# Included as system headers so their warnings, such as -Wsuggest-override, stay quiet
protobuf_inc = include_directories('thirdparty/protobuf-2.6.1/src', is_system: true)

# Static libraries shipped prebuilt with the SDK. Their names lack the "lib"
# prefix, so they are linked by path rather than found with find_library().
prebuilt = {}
foreach name : ['bitmap', 'choreoobjects', 'dmxloader', 'particles', 'shaderlib', 'tier2', 'tier3', 'vtf']
	prebuilt += {name: declare_dependency(link_args: lib_public / name + lib_ext)}
endforeach
foreach name : ['jpeglib', 'libspng', 'lzma', 'replay_common']
	prebuilt += {name: declare_dependency(link_args: lib_common / name + lib_ext)}
endforeach

#
# Projects
#

subdir('tier1')
subdir('mathlib')
subdir('raytrace')
subdir('vgui2/vgui_controls')
subdir('vgui2/matsys_controls')
subdir('game/shared/proto')
subdir('game/client')
subdir('game/server')
subdir('utils/serverplugin_sample')
subdir('materialsystem/stdshaders')
subdir('launcher_main')
