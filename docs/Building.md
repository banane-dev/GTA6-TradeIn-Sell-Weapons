# Building TradeIn

[Player guide](../README.md) · [TradeIn.ini](../TradeIn.ini) · [Third-party notices](../NOTICES.txt)

## Local build

Use Windows x64, Visual Studio 2022 C++ Build Tools with MSVC and the Windows SDK, and Python 3.10 or later on PATH. Open a shell at the repository root and run `.\build.cmd`. The normal build works offline from a clean checkout. It needs no game, launcher, SDK from a mod loader or sibling repositories.

| Output | Purpose |
|---|---|
| `dist\mods` | ASI, INI and the 18 language files in the installation layout |
| `dist\release` | ZIP, standalone ASI, documented `TradeIn.ini` and `SHA256SUMS.txt` |
| `build\test` | Offline test programs, mock ViceHook, synthetic records and the price report |

**Never install the test DLL.** Only use the installation files in `dist\mods` or the release ZIP. The build does not open the game, change a profile, sign a commit or upload files.

## What runs

1. `tools/catalogs.py` checks dictionary keys, UTF-8 byte limits and placeholders. It generates `build/locale_data.hpp` from the English and German defaults using the local `src/locale.hpp`.
2. MSVC compiles a Windows x64 ASI and embeds [NOTICES.txt](../NOTICES.txt). The host in `tests/test.cpp` loads the binary against a mock loader to test registration, build checks and unloading. The gameplay simulation checks that both controller and keyboard submit the removal on the confirming frame. It verifies a single payout after removal even when the shop UI updates late or a purchased weapon retains its locker entry. Test histories live under `build/test`.
3. `tests/pricing.hpp` checks the 90 models, 130 variants, compatible components and all eight default bonus rates against the numerical fixture in `tests/prices.inc`. The generated `build/test/prices.tsv` must match the [English](Prices.md), [German](Preisliste.md) and [French](Prix.md) tables. After an intentional pricing change, review the data, run `python tools/prices_report.py --update` and rebuild.
4. `tests/locales.cpp` reads the staged INI and dictionaries, checks the defaults, formats offers, checks automatic language selection and tests incomplete and regional translations.
5. `tools/release.py` checks that [TradeIn.ini](../TradeIn.ini) contains all 18 keys exactly once. It packages the tested plugin, INI, translations, instructions and notices, checks every archive entry and CRC, then compares the standalone ASI and INI with their copies in the archive. It writes SHA-256 digests for the ZIP, ASI and INI.

The [catalog](../src/catalog.inc) is ready to build. Optional regeneration uses `python tools/catalog.py` with the Kerosene source directory as its argument. Use the revision credited in the notices. The runtime reads local cash prices. The offline fixture is only compiled into the tests.

## Optional compatibility check

With `pefile` installed, `python tests/verify.py --help` lists the local file arguments for an additional read-only check. Provide the supported game image, ViceHook DLL and the matching native database. Pass `--zip` with the installation ZIP to check its contents. These reference files are external and unnecessary for the standard build.

The public plugin version is **1.0.1**. The build check still requires game build **1794606036**. The sales history format and the folder `%LOCALAPPDATA%\TradeIn` stay compatible with existing histories. The optional checks for Switchboard and SaddleGear handle shared map features. Neither plugin is required.
