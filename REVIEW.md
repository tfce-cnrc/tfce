# Review Guide

What to look for when reviewing this repository, whether a single change or the codebase as a whole. Conventions are defined in [CONTRIBUTING.md](CONTRIBUTING.md) and [CLAUDE.md](CLAUDE.md). This guide covers what tends to go wrong and what automation won't catch.

There are no automated tests, and the only CI workflow is the manually dispatched release. Nothing builds or checks a change before it lands, so the reviewer has to.

## Priorities

| Severity | Examples |
|---|---|
| **Blocking** | Memory corruption or crashes, anything a client can use to crash, stall or gain privileges on a server (or the reverse), hidden information sent to enemies, client/server desync, code with unclear provenance, broken Linux build |
| **Should fix** | Unintended gameplay changes, prediction errors, item descriptions that don't match behavior, stale generated files, dead code left by a removal |
| **Minor** | Naming, formatting, documentation style |

Don't spend review time on style in code inherited from Valve unless the change already touches it. It also makes merging from `upstream` harder.

## Scope

To see only what the mod has changed relative to Valve's SDK:

```bash
git diff upstream/master...master -- src
```

Most of that diff is deletion. For a full review, start with the code that is new or handles untrusted input:

1. Schema transfer: `src/game/shared/tf/tf_item_schema_network.cpp`
2. Schema and attribute parsing: `src/game/shared/econ/econ_item_schema.cpp`, `src/game/shared/tf/tf_attribute_definitions.cpp`
3. Parsers in `src/tier1`: `KeyValues.cpp` (binary form) and `keyvaluesjson.cpp`
4. Privileged commands: `src/game/server/tf/tf_loadout_commands.cpp`, and `cmd_give_powerplay` in `src/game/server/tf/tf_player.cpp`
5. Update check: `src/game/shared/tf/tf_update_check.cpp`
6. Damage, conditions and weapons: `tf_gamerules.cpp`, `tf_player_shared.cpp`, `tf_player.cpp`, `tf_weapon_*.cpp`
7. Release workflow: `.github/workflows/release.yml`

## Security and Trust

Clients don't trust servers, and servers don't trust clients. Players join servers run by strangers.

**Client to server** (console commands, `ClientCommandKeyValues`, userinfo ConVars, user commands)
* Are indices, sizes, enums and entity handles range checked before use?
* Can a client repeat the request cheaply to make the server do expensive work or send a lot of data? Is it rate limited?
* Is per-player state cleared on disconnect, so the next player in that slot doesn't inherit it?
* Does the server decide the outcome, rather than believing the client about damage, ammo, position or loadout?

**Server to client** (user messages, string tables, item schema, maps)
* Are lengths and offsets checked against the buffer, and decompressed sizes capped before allocating?
* Can a server-supplied string reach a file path, console command, URL or format string?

**Privileges**
* Does each new command check who issued it? `CON_COMMAND` on the server can be run by any connected client unless it checks or is flagged otherwise.
* Is an account identified by Steam ID only after Steam has authenticated it?
* Does the change give any account powers on servers it doesn't operate? The PowerPlay whitelist is intentional, as in TF2. Question anything beyond it.
* Are cheats and debugging aids behind `FCVAR_CHEAT` or `FCVAR_DEVELOPMENTONLY`?

**Information leaks**
* Is anything networked to all players that enemies shouldn't know (cloak, disguise, typing, health, loadout)? Hiding it in client code isn't enough. Use a team-only or owner-only send table or a send proxy.

## Networking and Prediction

* Each `SendProp` needs a `RecvProp` with the same name and type, in the matching table. Check that the bit count, range and signedness fit every possible value, including after a balance change.
* Networked members must be declared with the `CNetwork*` macros and written through them, or changes won't be sent.
* `CTFPlayer` was 57704 bytes in 64-bit builds when last measured. Network var offsets of 64 KB or more can't be recorded individually, so question large new members.
* User messages are limited to 255 bytes. A message registered with a fixed size must be written with exactly that size.
* Shared code runs on both sides, and predicted code runs several times per command on the client. Look for:
  * side effects such as sounds, effects or counters that repeat without an `IsFirstTimePredicted()` check
  * random numbers that don't use the shared, seeded functions
  * state that is read in prediction but is missing from the prediction table
  * `gpGlobals->curtime` compared against times set on only one side
* A ConVar read by shared code needs `FCVAR_REPLICATED`, or the client will predict with a different value.
* Consider high latency, packet loss, demo playback and SourceTV, not just a listen server.

## Gameplay and Balance

* Is every balance change intentional and mentioned in the commit message? Watch for refactors that alter numbers, rounding, or the order in which modifiers apply.
* Does the item's description match what the code does, including its sign, percentage and conditions?
* Do related implementations need the same change? The Sniper Rifle variants, for example, share behavior across several classes.
* What happens when it interacts with:
  * crits, mini-crits and damage falloff
  * ÜberCharge, resistances and overheal
  * cloak, Dead Ringer and disguises
  * buildings, reflected projectiles and self-damage
  * taunts, stuns, death, respawn and class or team changes
  * Mann vs. Machine, Halloween modes, bots and friendly fire
* Is a condition or timer cleared on every way out: death, respawn, class change, weapon switch, round restart?
* Are positions that spawn a projectile or an explosion traced first, so they can't pass through walls?
* Are repeating effects based on time rather than on frame or tick count?

## Item Schema

* Review `items_game.txt` as the source of truth. It began as output of `src/devtools/item_schema/build_items_game.py`, but is now edited directly and the script may be retired, so changes don't need to be mirrored there.
* Attribute definitions live in `tf_attribute_definitions.cpp`. Check the class name, effect type, storage and value format of new entries. Attribute hooks read values as floats, so an integer-stored definition read through a hook gives a wrong value.
* Is the attribute name spelled exactly as the code that hooks it? A mismatch in the hook's class name fails silently.
* Item definition indices must stay stable, since saved loadouts refer to them.
* Changing how the schema is parsed can change its version. Check that a client with a different schema still downloads it, reconnects and plays.
* `item_dump_attribute_descriptions <filename>` writes every item's attribute text. Diff its output before and after a schema change.

## C++ Correctness

* **Lifetime:** Use `CHandle`/`EHANDLE` for entities held across frames, and check them before use. Entities are removed with `UTIL_Remove`, not `delete`.
* **Null checks:** `ToTFPlayer`, `GetActiveWeapon`, `GetOwner`, `TFGameRules` and similar can return null, especially during connects, disconnects and level changes.
* **Containers:** Don't hold pointers or references into a `CUtlVector` while adding to it, or remove elements during a range-based `for`.
* **Strings:** Use the bounded `V_` functions with the correct destination size. Never pass outside text as a format string.
* **Overrides:** Mark them `override`. After changing a virtual function's signature, check all derived classes on both client and server.
* **Engine interfaces:** Never reorder or alter the virtual functions of interfaces shared with the engine, or the layout of structs passed to it. The engine is prebuilt and won't change to match.
* **Switches:** Mark intended fallthrough. Several inherited fallthroughs turned out to be bugs.
* **Asserts:** They are compiled out of `release` and `debug-lite` builds, so they can't be the only guard. Also check that they contain no needed side effects.
* **Floats:** Linux `release` and `debug-lite` builds use `-ffast-math`, so NaN and infinity checks through ordinary comparisons can be optimized away.
* **64-bit:** Look for pointers stored in `int`, and `long`, which differs in size between Linux and Windows.

## Removals

The project removes a lot of inherited code, so check what's left behind:

* References in `.res` files, scripts, localization, `meson.build`, FGDs and VScript bindings
* Maps and MvM population files that still name a removed entity, item or input
* ConVars and commands that no longer do anything
* Behavior that other features relied on, such as an initialization or a precache

## UI

* Check 4:3, 16:9 and ultrawide, and both low and high resolutions.
* Do controller and keyboard navigation reach every control, and return somewhere sensible?
* Does the panel survive `hud_reloadscheme`, a resolution change, and being opened both in a game and from the main menu?
* Are strings localized rather than hardcoded? Edit `localization/en.json`, not the generated `tfce_english.txt`.

## Build and Release

* New source files must be added to the client and/or server `meson.build`.
* Windows builds are untested and disabled in the release workflow. Avoid GCC-only code, but don't assume Windows works.
* `steam.inf` versions are bumped by the release workflow and shouldn't be edited by hand.
* Build products, caches and personal configuration shouldn't be committed.
* In workflows, check that untrusted input isn't expanded directly into shell scripts, permissions are no wider than needed, and third-party actions are trusted. The release job can push to `master`.

## Provenance and Licensing

* Is the origin of each contribution clear? Don't accept code from leaked or otherwise unlicensed Source engine code, even when reworked.
* Do third-party code and assets come with a compatible license and attribution (`ThirdPartyLegalNotices.txt`)?
* AI-generated code is allowed, but the contributor must understand it and be able to explain it. Be alert to invented APIs, comments that don't match the code, needless abstraction, and duplicates of existing helpers.

## Conventions Worth Checking

* Tabs, and the naming prefixes in `CLAUDE.md`.
* New ConVars outside an existing family start with `sv_` or `cl_`. New commands start with `cmd_`, or `cmd_sv_` for privileged server commands.
* New documentation comments use `///` with Doxygen syntax.
* Commit messages explain why the change was made and any effect players or server operators will notice.

## Before Approving

- [ ] `./src/buildmeson release` succeeds without new warnings
- [ ] `./src/buildmeson debug` succeeds, and the changed feature runs without new asserts
- [ ] `scripts/build_localization.py check` passes, if strings changed
- [ ] The feature was tried in game, and on a dedicated server with a separate client if it touches networking or prediction
- [ ] For gameplay changes, it was tried with simulated latency (`net_fakelag`) and with bots
- [ ] The console shows no new errors on startup, map load and map change
