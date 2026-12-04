# Meson build for the Linux game binaries.
#
# Configure and build inside the Steam Runtime 3 (Sniper) SDK, as ./buildmeson does:
#   CC=x86_64-linux-gnu-gcc CXX=x86_64-linux-gnu-g++ meson setup _meson_/release -Dsdk_config=release
#   meson compile -C _meson_/release
#   meson install -C _meson_/release    # copies binaries into ../game
#
# -Dsdk_config also takes debug, or release-lite for an optimized build without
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

src_root = meson.current_source_dir()
game_dir = get_option('game_dir') != '' ? get_option('game_dir') : fs.parent(src_root) / 'game'
mod_bin_dir = game_dir / 'mod_tf' / 'bin' / 'linux64'
game_bin_dir = game_dir / 'bin' / 'linux64'
version_script = files('devtools/version_script.linux.txt')

#
# Compiler flags
#

# release-lite is release without debug info.
sdk_config = get_option('sdk_config')
if sdk_config == 'debug'
	opt_args = ['-O0', '-ggdb3', '-fvar-tracking-assignments', '-fno-delete-null-pointer-checks']
	config_defines = ['-DDEBUG', '-D_DEBUG']
else
	opt_args = [
		'-O2', '-fno-strict-aliasing', '-ffast-math', '-fno-omit-frame-pointer',
		'-fno-delete-null-pointer-checks', '-ftree-vectorize', '-fpredictive-commoning', '-funswitch-loops',
	]
	opt_args += sdk_config == 'release-lite' ? ['-g0'] : ['-g', '-fvar-tracking-assignments']
	config_defines = ['-DNDEBUG']
endif

# The prebuilt static libraries carry their own debug info, so release-lite
# also has the linker drop it.
debug_link_args = sdk_config == 'release-lite' ? ['-Wl,--strip-debug'] : []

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
	'-DSOURCESDK', '-DSOURCE_HAS_FREETYPE', config_defines,
	'-DGNUC', '-DPOSIX', '-DCOMPILER_GCC', '-D_DLL_EXT=.so', '-D_LINUX', '-DLINUX', '-DPLATFORM_64BITS',
	'-D_POSIX', '-DBINK_VIDEO', '-DGL_GLEXT_PROTOTYPES', '-DDX_TO_GL_ABSTRACTION', '-DUSE_SDL', '-DDEV_BUILD',
	'-DFRAME_POINTER_OMISSION_DISABLED', '-D_DLL_PREFIX=lib', '-D_EXTERNAL_DLL_EXT=.so', '-D_LINUX=1',
	'-D_LINUXSTEAMRT64=1', '-D_POSIX=1', '-DLINUX=1', '-DLINUX64=1', '-DLINUXSTEAMRT64=1', '-DPOSIX=1',
]
cpp_only_args = [
	'-Wno-overloaded-virtual', '-Wno-placement-new', '-Wno-c++20-compat', '-Wno-mismatched-new-delete',
	'-Wno-class-memaccess', '-Wno-conversion-null', '-Wno-invalid-offsetof', '-Wno-reorder',
	# Catch overrides that silently stopped matching their base, and unmarked switch fallthrough
	'-Wsuggest-override', '-Wimplicit-fallthrough',
]

# tier1's one C file (LzmaDec.c) is built as C; VPC compiled it as C++. Its
# header declares the functions extern "C", so the symbols are the same.
add_project_arguments(common_args, language: ['c', 'cpp'])
add_project_arguments(cpp_only_args, language: 'cpp')

# These cancel the strncpy/sprintf/PROTECTED_THINGS_ENABLE poisoning that some
# targets define, which the POSIX builds have never used. Every target adds
# them last in its cpp_args so they come after its own defines.
post_define_args = ['-Usprintf', '-Ustrncpy', '-UPROTECTED_THINGS_ENABLE']

freetype_inc = include_directories('/usr/include/freetype2')
sdl2_inc = include_directories('/usr/include/SDL2')

#
# Linker flags
#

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

# libtier0.so and libvstdlib.so have no SONAME, so they must be linked with -l
# for DT_NEEDED to name the library instead of the path it was linked from.
tier0_dep = declare_dependency(link_args: ['-L' + lib_public, '-ltier0'])
vstdlib_dep = declare_dependency(link_args: ['-L' + lib_public, '-lvstdlib'])
steam_api_dep = declare_dependency(link_args: ['-L' + lib_public, '-lsteam_api'])
protobuf_dep = declare_dependency(link_args: src_root / 'thirdparty' / 'protobuf-2.6.1' / 'bin' / 'linux64' / 'libprotobuf.a')
# Included as system headers so their warnings, such as -Wsuggest-override, stay quiet
protobuf_inc = include_directories('thirdparty/protobuf-2.6.1/src', is_system: true)

rt_dep = cxx.find_library('rt')
z_dep = cxx.find_library('z')
sdl2_dep = cxx.find_library('SDL2')

# Static libraries shipped prebuilt with the SDK. Their names lack the "lib"
# prefix, so they are linked by path rather than found with find_library().
prebuilt = {}
foreach name : ['bitmap', 'choreoobjects', 'dmxloader', 'particles', 'shaderlib', 'tier2', 'tier3', 'vtf']
	prebuilt += {name: declare_dependency(link_args: lib_public / name + '.a')}
endforeach
foreach name : ['jpeglib', 'libspng', 'lzma', 'replay_common']
	prebuilt += {name: declare_dependency(link_args: lib_common / name + '.a')}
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
