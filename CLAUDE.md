# Team Fortress: Canaric Edition (Source SDK 2013)

This project is derived from the open source Source SDK for developing games on the Source Engine. It is specifically a Team Fortress 2 mod derived the code provided as part of the SDK.

Building the SDK produces two relevant binaries, these being shared libraries named `client` and `server`. Both can be run by the Source Engine executable on a client machine, while a server machine only uses the `server` binary. On Linux, all Source Engine binaries should be linked against the pertinent Steam runtime.

# Before Making Changes
Fetch the `upstream` remote. If `upstream/master` diverges, ensure that the local `master` branch is rebased onto `upstream/master`. Then, ensure other branches that are to be worked on are similarly rebased onto the new `master` (i.e. `git rebase --onto master master@{1} <branch>`)

# Commands
Build game binaries: Run `./src/buildmeson release-lite` (optionally `debug`, `release-lite` - an optimized build without any debug info, or `release` - the default)
Debugging with GDB: Use `gdbserver` from the Steam Linux 3.0 (Sniper) runtime via `GAME_DEBUGGER="gdbserver 127.0.0.1:1234" ./game/tfce.sh` and debug via `gdb --eval-command="target remote localhost:1234"`

# Versioning
`game/tfce/steam.inf` holds the network version. On connect, the engine compares the client's `PatchVersion` string against the server's and rejects mismatches. Increment `PatchVersion` (and keep `ClientVersion`/`ServerVersion` equal to it) for every release, since any client/server code change can desync gameplay even when networked variables are unchanged.
* Keep it a positive integer without leading zeros. It may grow past four digits, as TF2's own `steam.inf` does. The engine compares the strings with `strncmp` limited to the server string's length, so a server version that is a prefix of a client version accepts that client (e.g. server `2001` accepts client `20015`).
* Never use `2000`. It is a magic value that disables both the version check and `sv_pure` whitelists.

`TF_ITEM_SCHEMA_LAYOUT` in `src/game/shared/tf/tf_item_schema_network.h` is a separate number for the structure of the item schema. Increase it when a change to the game makes it unable to read item schemas from before the change, or the other way around. Clients keep the schemas that servers sent them, to edit loadouts for those servers while disconnected, and use this number to skip the ones they can't read anymore. It isn't networked and doesn't need to change for new or rebalanced items.

Releases are cut by the manually dispatched `Release` workflow (`.github/workflows/release.yml`) on `master`. The workflow:
* Tags the release `v<number>`, where `<number>` starts at `1` and goes up by one with each full release.
* Treats a non-empty `prerelease` input as a pre-release label and appends it after a dash (e.g. `v3-rc1`). A pre-release doesn't use up `<number>`, so it shares its number with the full release that follows. It still needs its own `PatchVersion` and is followed by a version bump.
* Refuses to release unless `PatchVersion` is greater than the previous release's.
* After publishing, commits the incremented `PatchVersion`/`ClientVersion`/`ServerVersion` to `master`. The version in `master` is therefore already the one the next release ships, so don't bump it by hand.

# Code Style
Use tabular indentation.

Member variables should be prefixed with `m_`. Global variables should be prefixed with `g_` Classes should be prefixed with `C`, enums with `E`, and structs with `S`. Classes with `abstract_class` and consisting of virtual functions are to be prefixed with `I` instead of `C`. Client specific classes should instead be defined with `C_`.

# Terminology

+-----------+-------------------+
| Code Name | Common Name       |
+-----------+-------------------+
| Paintkit  | War Paint         |
| Quests    | Contracts         |
| Rune      | Mannpower Powerup |
| Armory    | Mann Co. Catalog  |
+-----------+-------------------+

The *Mann Co. Catalog* specifically is the in-game wiki-like interface for viewing items, showing their base descriptions and attributes.

In the context of the item system, *attributes* commonly refer to weapon parameters that are adjusted in the schema.

Demos are files recorded by clients which store player commands for reproducible game playback.

HLTV or SourceTV is a system for broadcasting the entire server state, independently of game traffic, for spectating clients to view. Server state containing entire game information can also be recorded in a specific type of demo that can be referred to as replay demos.
