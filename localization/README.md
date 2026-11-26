# Localization

The mod's strings are kept here as JSON, one file per language. `en.json` holds
the English strings and is the file to edit when adding or changing a string.
The others are translations, named by locale code (`fr.json`, `pt_BR.json`,
`zh_Hans.json`).

The game can't read JSON. It reads `game/tfce/resource/tfce_<language>.txt`,
which is written from these files by:

```
scripts/build_localization.py build
```

Run it after changing any of the JSON files, and commit the files it writes.
`build_localization.py check` fails if any of them are out of date, for use in
CI.

Text is written as the player sees it: use a real line break rather than `\n`.
Keep values like `%s1` in translations, since the game replaces them.

A translation may leave strings out. The game shows those in English.

To add a language the script doesn't know yet, add its locale code and the
game's name for it (Steam's language API name) to `LANGUAGES` in the script.
