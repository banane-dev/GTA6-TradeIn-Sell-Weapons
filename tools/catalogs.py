"""Validate UTF-8 mod dictionaries, generate typed built-in fallbacks and stage locales."""
import argparse
import configparser
import json
from pathlib import Path
import re
import shutil

ROOT = Path(__file__).resolve().parents[1]
LANGUAGES = "en de es fr it pt ru zh zh-tw ja ko pl tr id hi bn ar ur".split()


def read(path):
    ini = configparser.ConfigParser(interpolation=None, delimiters=("=",))
    ini.optionxform = str
    with path.open(encoding="utf-8-sig") as file:
        ini.read_file(file)
    assert ini.sections() == ["Text"] and not ini.defaults(), path
    assert path.stat().st_size <= 65536, path
    return dict(ini["Text"])


def limit(key):
    if key in ("Row", "PaidRow", "Promo", "WheelSpecial", "WheelValue"):
        return 112
    if key in ("Hours", "Minutes", "HoursMinutes"):
        return 48
    if key.startswith(("Family", "Item")):
        return 79
    if key in ("Wait", "ShopOpen"):
        return 92
    return 191 if key in ("PausedBody", "Unresolved") else 110


def prepare(stage=False):
    base = ROOT
    mod = "TradeIn"
    paths = list((base/"locales").glob("*.ini"))
    data = {p.stem: read(p) for p in paths}
    assert set(LANGUAGES) == data.keys(), (mod, set(LANGUAGES) ^ data.keys())
    en, de = data["en"], data["de"]
    for code, values in data.items():
        assert values.keys() == en.keys(), (mod, code, values.keys() ^ en.keys())
        for key, text in values.items():
            where = f"{mod}/{code}/{key}"
            assert re.fullmatch(r"[A-Z][A-Za-z0-9]+", key), where
            assert text and not re.search(r"[\x00-\x1f\x7f~<>]", text), where
            fields = re.compile(r"\{[a-z]+\}")
            tokens = fields.findall(text)
            assert sorted(tokens) == sorted(fields.findall(en[key])), where
            assert len(set(tokens)) == len(tokens) and not re.search("[{}]", fields.sub("", text)), where
            length = len(text.encode())
            assert length <= limit(key), (where, length, limit(key))
    def quote(s):
        return json.dumps(s, ensure_ascii=False)
    lines = ["// Generated from locales/en.ini and de.ini by tools/catalogs.py.",
             "#pragma once", '#include "../src/locale.hpp"',
             "namespace trade::msg {", "enum Key {"]
    lines += [f"    {k}," for k in en]
    lines += ["};", "inline constexpr l10n::Entry entries[]={"]
    for k, english in en.items():
        lines.append(f'    {{"{k}",{quote(english)},{quote(de[k])},{limit(k)}}},')
    lines += ["};", "using Text=l10n::Text<entries>;", "using Pack=l10n::Pack<entries>;", "}", ""]
    header = base/"build/locale_data.hpp"
    header.parent.mkdir(exist_ok=True)
    header.write_text("\n".join(lines), encoding="utf-8")
    if stage:
        dst = base/"dist/mods/Localization"/mod
        dst.mkdir(parents=True, exist_ok=True)
        for p in paths:
            shutil.copyfile(p, dst/p.name)
    print(f"{mod} OK: {len(en)} keys x {len(data)} locales")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stage", action="store_true")
    prepare(parser.parse_args().stage)
