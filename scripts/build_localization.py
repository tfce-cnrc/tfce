#!/usr/bin/env python3
"""Builds the mod's localization files from JSON files.

The game reads the mod's strings from game/tfce/resource/tfce_<language>.txt,
Valve's KeyValues format saved as UTF-16 LE. It loads the English file first
and the player's language over it, so a string missing from a translation
shows in English. That format is awkward to diff, merge and translate, so the
strings are kept in localization/<code>.json, one flat object of token to text
per language:

- localization/en.json is the source of truth for the English strings. Edit it
  rather than tfce_english.txt, which this script writes from it.
- The other JSON files are translations, named by locale code (fr, pt_BR,
  zh_Hans), which LANGUAGES maps to the name the game uses (french, brazilian,
  schinese).

Commands:
  build   Write tfce_<language>.txt for English and every translation. A file
          is only rewritten if its strings changed, so formatting alone never
          causes a diff.
  check   Exit with an error if any tfce_<language>.txt is out of date with
          its JSON file, for CI.
  export  Write localization/en.json from tfce_english.txt. Only needed once,
          to start keeping the strings in JSON.

Text in the JSON files is what the player sees: a line break is a real line
break, not "\\n". The game's reader only understands \\n and \\" in a quoted
string, so text that would need any other escape is rejected.
"""

import argparse
import json
import sys
from pathlib import Path

PROJECT_ROOT = Path(__file__).resolve().parents[1]
JSON_DIR = PROJECT_ROOT / "localization"
RESOURCE_DIR = PROJECT_ROOT / "game" / "tfce" / "resource"
FILE_PREFIX = "tfce"
SOURCE_CODE = "en"

# Locale code -> language name the game uses in file names. Steam's
# language names are listed at
# https://partner.steamgames.com/doc/store/localization/languages
LANGUAGES = {
    "en": "english",
    "bg": "bulgarian",
    "cs": "czech",
    "da": "danish",
    "de": "german",
    "el": "greek",
    "es": "spanish",
    "es_419": "latam",
    "fi": "finnish",
    "fr": "french",
    "hu": "hungarian",
    "it": "italian",
    "ja": "japanese",
    "ko": "koreana",
    "nb_NO": "norwegian",
    "nl": "dutch",
    "pl": "polish",
    "pt": "portuguese",
    "pt_BR": "brazilian",
    "ro": "romanian",
    "ru": "russian",
    "sv": "swedish",
    "th": "thai",
    "tr": "turkish",
    "uk": "ukrainian",
    "vi": "vietnamese",
    "zh_Hans": "schinese",
    "zh_Hant": "tchinese",
}

# Limits of the game's reader, in UTF-16 code units including the terminator.
MAX_KEY_LENGTH = 128
MAX_VALUE_LENGTH = 4096

ENGLISH_PREFIX = "[english]"


class LocalizationError(Exception):
    pass


#-----------------------------------------------------------------------------
# Reading KeyValues localization files
#-----------------------------------------------------------------------------

def _read_token(text, pos):
    """Reads one token the way the game's ReadUnicodeToken does. Returns
    (token, quoted, new position), or (None, False, pos) at the end."""
    length = len(text)
    while pos < length and text[pos].isspace():
        pos += 1
    if pos >= length:
        return None, False, pos

    if text[pos] == '"':
        pos += 1
        chars = []
        while pos < length and text[pos] != '"':
            if text[pos] == "\\" and pos + 1 < length and text[pos + 1] == "n":
                chars.append("\n")
                pos += 2
            elif text[pos] == "\\" and pos + 1 < length and text[pos + 1] == '"':
                chars.append('"')
                pos += 2
            else:
                chars.append(text[pos])
                pos += 1
        pos += 1  # closing quote
        return "".join(chars), True, pos

    start = pos
    while pos < length and not text[pos].isspace():
        pos += 1
    return text[start:pos], False, pos


def read_localization_file(path):
    """Returns (language, {token: text}, {token: english text}) from a game
    localization file. The last mapping holds a translation's [english] lines."""
    data = path.read_bytes()
    if data.startswith(b"\xff\xfe"):
        text = data[2:].decode("utf-16-le")
    else:
        text = data.decode("utf-8-sig")

    language = None
    tokens = {}
    english = {}
    in_tokens = False
    pos = 0
    while True:
        key, key_quoted, pos = _read_token(text, pos)
        if key is None:
            break
        if not key_quoted and key.startswith("//"):
            end = text.find("\n", pos)
            pos = len(text) if end < 0 else end
            continue
        if not key_quoted and key in ("{", "}"):
            if key == "}" and in_tokens:
                in_tokens = False
            continue

        value, value_quoted, pos = _read_token(text, pos)
        if value is None:
            break
        if not value_quoted and value == "{":
            if key.lower() == "tokens":
                in_tokens = True
            continue

        if not in_tokens:
            if key.lower() == "language":
                language = value
            continue

        # A conditional like [$WIN32] can't be kept in JSON, so refuse it
        # rather than silently dropping the condition.
        after, after_quoted, after_pos = _read_token(text, pos)
        if after is not None and not after_quoted and after.startswith("[$"):
            raise LocalizationError(f"{path}: token {key!r} has a conditional {after}, which isn't supported")

        if key.lower().startswith(ENGLISH_PREFIX):
            english[key[len(ENGLISH_PREFIX):]] = value
        else:
            tokens[key] = value

    return language, tokens, english


#-----------------------------------------------------------------------------
# Writing KeyValues localization files
#-----------------------------------------------------------------------------

def _escape(path_label, key, value):
    if len(key) + 1 > MAX_KEY_LENGTH:
        raise LocalizationError(f"{path_label}: token {key!r} is longer than {MAX_KEY_LENGTH - 1} characters")
    if len(value.encode("utf-16-le")) // 2 + 1 > MAX_VALUE_LENGTH:
        raise LocalizationError(f"{path_label}: text of {key!r} is longer than the game reads")
    if "\\n" in value or value.endswith("\\") or "\\\"" in value:
        raise LocalizationError(f"{path_label}: text of {key!r} has a backslash the game would read as an escape")
    if '"' in key or "\n" in key:
        raise LocalizationError(f"{path_label}: token {key!r} has a quote or line break")
    if "\r" in value:
        raise LocalizationError(f"{path_label}: text of {key!r} has a carriage return")
    return value.replace('"', '\\"').replace("\n", "\\n")


def format_localization_file(language_name, tokens, english, path_label):
    """Returns the bytes of a game localization file. english, if given, adds
    an [english] line before each translated token, as Valve's files have, so
    a stale translation can be spotted in the file itself."""
    lines = [
        '"lang"',
        "{",
        f'"Language" "{language_name.capitalize()}"',
        '"Tokens"',
        "{",
    ]
    for key, value in tokens.items():
        if english is not None and key in english:
            lines.append(f'\t"{ENGLISH_PREFIX}{key}"\t\t"{_escape(path_label, key, english[key])}"')
        lines.append(f'\t"{key}"\t\t"{_escape(path_label, key, value)}"')
    lines.append("}")
    lines.append("}")
    text = "\r\n".join(lines) + "\r\n"
    return b"\xff\xfe" + text.encode("utf-16-le")


#-----------------------------------------------------------------------------
# JSON files
#-----------------------------------------------------------------------------

def read_json(path):
    with path.open(encoding="utf-8") as f:
        data = json.load(f)
    if not isinstance(data, dict) or not all(isinstance(k, str) and isinstance(v, str) for k, v in data.items()):
        raise LocalizationError(f"{path}: expected one object of token to text")
    return data


def write_json(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", encoding="utf-8", newline="\n") as f:
        json.dump(data, f, ensure_ascii=False, indent=4)
        f.write("\n")


def translation_codes():
    codes = []
    for path in sorted(JSON_DIR.glob("*.json")):
        code = path.stem
        if code == SOURCE_CODE:
            continue
        if code not in LANGUAGES:
            raise LocalizationError(f"{path}: no game language is known for locale {code!r}; add it to LANGUAGES")
        codes.append(code)
    return codes


#-----------------------------------------------------------------------------
# Building
#-----------------------------------------------------------------------------

def planned_files():
    """Yields (output path, language name, tokens, english lines or None,
    source JSON path) for every file the build writes."""
    source_path = JSON_DIR / f"{SOURCE_CODE}.json"
    source = read_json(source_path)
    yield RESOURCE_DIR / f"{FILE_PREFIX}_{LANGUAGES[SOURCE_CODE]}.txt", LANGUAGES[SOURCE_CODE], source, None, source_path

    for code in translation_codes():
        path = JSON_DIR / f"{code}.json"
        translation = read_json(path)
        # Keep the English order, and drop tokens English no longer has and
        # strings no one has translated yet, which the game shows in English.
        tokens = {key: translation[key] for key in source if translation.get(key)}
        yield RESOURCE_DIR / f"{FILE_PREFIX}_{LANGUAGES[code]}.txt", LANGUAGES[code], tokens, source, path


def is_up_to_date(path, tokens, english):
    if not path.exists():
        return False
    _, current_tokens, current_english = read_localization_file(path)
    if current_tokens != tokens:
        return False
    if english is not None:
        return current_english == {key: english[key] for key in tokens}
    return True


def command_build(_args):
    for path, language_name, tokens, english, source_path in planned_files():
        label = str(source_path.relative_to(PROJECT_ROOT))
        data = format_localization_file(language_name, tokens, english, label)
        rel = path.relative_to(PROJECT_ROOT)
        if is_up_to_date(path, tokens, english):
            print(f"{rel}: up to date ({len(tokens)} strings)")
            continue
        path.write_bytes(data)
        print(f"{rel}: written ({len(tokens)} strings)")
    return 0


def command_check(_args):
    stale = []
    for path, language_name, tokens, english, source_path in planned_files():
        # Formatting the file also validates the text.
        format_localization_file(language_name, tokens, english, str(source_path.relative_to(PROJECT_ROOT)))
        if not is_up_to_date(path, tokens, english):
            stale.append(path.relative_to(PROJECT_ROOT))
    for path in stale:
        print(f"{path} is out of date; run {Path(__file__).relative_to(PROJECT_ROOT)} build", file=sys.stderr)
    return 1 if stale else 0


def command_export(args):
    source_path = RESOURCE_DIR / f"{FILE_PREFIX}_{LANGUAGES[SOURCE_CODE]}.txt"
    json_path = JSON_DIR / f"{SOURCE_CODE}.json"
    if json_path.exists() and not args.force:
        raise LocalizationError(f"{json_path.relative_to(PROJECT_ROOT)} exists; pass --force to overwrite it")
    _, tokens, _ = read_localization_file(source_path)
    write_json(json_path, tokens)
    print(f"{json_path.relative_to(PROJECT_ROOT)}: written ({len(tokens)} strings)")
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("build", help="write the game's localization files from the JSON files").set_defaults(func=command_build)
    commands.add_parser("check", help="fail if a game localization file is out of date").set_defaults(func=command_check)
    export = commands.add_parser("export", help="write localization/en.json from tfce_english.txt")
    export.add_argument("--force", action="store_true", help="overwrite an existing en.json")
    export.set_defaults(func=command_export)
    args = parser.parse_args()
    try:
        return args.func(args)
    except LocalizationError as e:
        print(f"error: {e}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
