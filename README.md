# Team Fortress: Canaric Edition

A mod of Team Fortress 2 aiming to iterate on gameplay and content curation, pushing it forward with new ideas and removing the old cruft and questionable content.

*AI Disclosure: This mod is/was, in some part, iteratively developed via heavy LLM code generation under consistent human direction.*

## Installing & Running

Visit [Releases](https://github.com/tfce-cnrc/tfce/releases) to download the latest stable releases.

Then, ensure the following required software is installed for launching the mod:

* Steam, via Steam:
  * Team Fortress 2
  * Source SDK Base 2013 Multiplayer

After fulfilling the requirements, this mod can be registered as a non-Steam game/Source mod through the following steps:

Copy/move the game folder into your system respective `Steam/steamapps/sourcemods` folder, then start or restart your Steam client. After you log in to Steam again, the game will appear in your Steam library if installed properly.

## Build instructions

Clone the repository using the following command:

`git clone https://github.com/tfce-cnrc/tfce`

Note: For those familiar with the SDK, the game binaries are now built with [Meson](https://mesonbuild.com) for Linux and Windows. Valve's VPC project generator and VPC files have been removed.

### Linux

Compilation requirements:
 - podman

For using the svg/iconographic asset generation script, ensure the following is installed:
- Python 3.14
- pip, and via pip (installable via `pip install -r requirements.txt`):
  - sourcepp
  - ffmpeg-python
- ffmpeg

Inside the cloned directory, run:
```bash
./src/buildmeson
```

This builds all the projects inside the Steam Runtime 3 (Sniper) SDK container and copies the binaries into `game`. Pass `debug` for a build with integrated debug symbols, or `release` for an optimized build without debug info; the default is `debug-lite`, an optimized build with its debug information split into separate files.

For asset generation, run:
```bash
./scripts/generate_assets.py
```

From the root of the cloned directory, you can then navigate to `game` and run the mod launcher:
```bash
./tfce_linux64
```

Alternatively, you can copy `game` to your system respective `Steam/steamapps/sourcemods` folder or bind mount (not symlink) `game` to a new folder within the same `sourcemods` folder.

### Windows (Untested)

*The following content in this section was mostly LLM generated and remains untested or verified. Consult a developer before attempting.*

Requirements:
 - Source SDK 2013 Multiplayer installed via Steam
 - Visual Studio 2022 with the "Desktop development with C++" workload
 - Python with Meson and Ninja (`pip install meson ninja`)

From an "x64 Native Tools Command Prompt for VS 2022", inside the cloned directory, navigate to `src` and run:
```bat
meson setup _meson_\debug-lite --native-file windows.ini -Dsdk_config=debug-lite
meson compile -C _meson_\debug-lite
meson install -C _meson_\debug-lite
```

`-Dsdk_config` takes the same `debug`, `debug-lite` and `release` values as on Linux.

From the root of the cloned directory, you can then navigate to `game` and run the mod launcher:
```
./tfce_win64.exe
```

## Contributing

See [CONTRIBUTING.md](./CONTRIBUTING.md)

## License

The SDK is licensed to users on a non-commercial basis under the [SOURCE 1 SDK LICENSE](LICENSE), which is contained in the [LICENSE](LICENSE) file in the root of the repository.