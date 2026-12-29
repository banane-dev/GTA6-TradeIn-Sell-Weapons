"""Package the tested TradeIn files. Does not install or upload anything."""
from configparser import ConfigParser
from hashlib import sha256
from pathlib import Path
import re
from shutil import copyfile
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

ROOT = Path(__file__).resolve().parents[1]
MODS = ROOT / "dist/mods"
OUTPUT = ROOT / "dist/release"


def main():
    version = re.search(r'"FileVersion",\s*"([\d.]+)', (ROOT / "src/version.rc").read_text(encoding="utf-8"))[1]
    binary = MODS / "TradeIn.asi"
    data = binary.read_bytes()
    assert data == (ROOT / "build/test/TradeIn.asi").read_bytes() == (ROOT / "build/TradeIn.asi").read_bytes()
    assert (ROOT / "NOTICES.txt").read_bytes() in data
    ini = MODS / "TradeIn.ini"
    assert ini.read_bytes() == (ROOT / ini.name).read_bytes()
    # Check the shipped keys explicitly. Runtime defaults can mask a missing key.
    config = ConfigParser(interpolation=None)
    config.optionxform = str
    config.read_string(ini.read_text(encoding="utf-8"))
    assert config.sections() == ["TradeIn"] and not config.defaults()
    assert set(config["TradeIn"]) == {
        "SalesPerShop", "WindowHours", "SellLegendaryWeapons", "LegendaryMultiplier",
        "BasePercent", "PartsPercent", "FinishPercent", "MaxPercent", "RoundTo",
        "BonusChance", "BonusHours", "BonusMinPercent", "BonusMaxPercent", "BonusStepPercent",
        "MapMarkers", "WheelPrice", "Language", "Diagnostics",
    }
    files = {binary.name: binary, ini.name: ini,
             "INSTALL.txt": ROOT / "docs/INSTALL.txt", "NOTICES.txt": ROOT / "NOTICES.txt"}
    for language in sorted((ROOT / "locales").glob("*.ini")):
        name = f"Localization/TradeIn/{language.name}"
        assert (MODS / name).read_bytes() == language.read_bytes()
        files[name] = MODS / name
    assert len(files) == 22

    OUTPUT.mkdir(parents=True, exist_ok=True)
    plugin = OUTPUT / binary.name
    copyfile(binary, plugin)
    settings = OUTPUT / ini.name
    copyfile(ini, settings)
    archive = OUTPUT / f"TradeIn-{version}-VODKA.zip"
    # Stable entry order and ZIP epoch keep machine paths and file times out.
    with ZipFile(archive, "w") as out:
        for name, file in files.items():
            entry = ZipInfo(name)
            entry.create_system = 0
            entry.external_attr = 0x20
            out.writestr(entry, file.read_bytes(), compress_type=ZIP_DEFLATED, compresslevel=9)
    with ZipFile(archive) as check:
        assert check.namelist() == list(files) and check.testzip() is None
        for name, file in files.items():
            assert check.read(name) == file.read_bytes(), name
        assert check.read(plugin.name) == plugin.read_bytes() == data
        assert check.read(settings.name) == settings.read_bytes()

    sums = "".join(f"{sha256(f.read_bytes()).hexdigest()}  {f.name}\n" for f in (archive, plugin, settings))
    (OUTPUT / "SHA256SUMS.txt").write_text(sums, encoding="ascii", newline="\n")
    print(f"Verified {len(files)} archive entries and matching downloads in dist/release.")


if __name__ == "__main__":
    main()
