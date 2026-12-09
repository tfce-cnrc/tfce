# Source SDK 2013

Source code for Source SDK 2013.

Contains the game code for Half-Life 2, HL2: DM and TF2.

**Now including Team Fortress 2! ✨**

## Build instructions

Clone the repository using the following command:

`git clone https://github.com/ValveSoftware/source-sdk-2013`

The game binaries are built with [Meson](https://mesonbuild.com) for Linux and Windows. Valve's VPC project generator, and with it the Windows Visual Studio projects, has been removed.

### Linux

Requirements:
 - Source SDK 2013 Multiplayer installed via Steam
 - podman

Inside the cloned directory, navigate to `src`, run:
```bash
./buildmeson
```

This builds all the projects inside the Steam Runtime 3 (Sniper) SDK container and copies the binaries into `game`. Pass `debug` for an unoptimized build, or `release-lite` for an optimized build without debug info; the default is `release`. Build files are kept under `src/_meson_`, one directory per configuration.

You can then, in the root of the cloned directory, you can navigate to `game` and run your mod by launching the build launcher for your mod project, eg:
```bash
./tfce
```

*Mods that are distributed on Steam MUST be built against the Steam Runtime, which the above steps will automatically do for you.*

### Windows

Requirements:
 - Source SDK 2013 Multiplayer installed via Steam
 - Visual Studio 2022 with the "Desktop development with C++" workload
 - Python with Meson and Ninja (`pip install meson ninja`)

From an "x64 Native Tools Command Prompt for VS 2022", inside the cloned directory, navigate to `src` and run:
```bat
meson setup _meson_\release --native-file windows.ini -Dsdk_config=release
meson compile -C _meson_\release
meson install -C _meson_\release
```

`windows.ini` is required: it makes Meson use MSVC's permissive mode, no C++ exceptions and the static runtime, as the prebuilt libraries expect. `-Dsdk_config` takes the same `debug`, `release-lite` and `release` values as on Linux. The binaries are copied into `game`, where `tfce_win64.exe` launches the mod.

## Distributing your Mod

There is guidance on distributing your mod both on and off Steam available at the following link:

https://partner.steamgames.com/doc/sdk/uploading/distributing_source_engine

## Additional Resources

- [Valve Developer Wiki](https://developer.valvesoftware.com/wiki/Source_SDK_2013)

## License

The SDK is licensed to users on a non-commercial basis under the [SOURCE 1 SDK LICENSE](LICENSE), which is contained in the [LICENSE](LICENSE) file in the root of the repository.

For more information, see [Distributing your Mod](#markdown-header-distributing-your-mod).
