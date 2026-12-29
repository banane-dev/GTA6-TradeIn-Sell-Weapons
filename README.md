# TradeIn · Sell Weapons at Gun Shops in GTA VI

[**Download v1.0.1 (ZIP)**](https://github.com/banane-dev/GTA6-TradeIn-Sell-Weapons/releases/download/v1.0.1/TradeIn-1.0.1-VODKA.zip) · [ASI only](https://github.com/banane-dev/GTA6-TradeIn-Sell-Weapons/releases/download/v1.0.1/TradeIn.asi) · [TradeIn.ini](https://github.com/banane-dev/GTA6-TradeIn-Sell-Weapons/releases/download/v1.0.1/TradeIn.ini) · [Release notes](https://github.com/banane-dev/GTA6-TradeIn-Sell-Weapons/releases/tag/v1.0.1)

**Story Mode** · [Install](docs/INSTALL.txt) · [Deutsch](docs/Deutsch.md) · [Français](docs/Francais.md) · [All 90 prices](docs/Prices.md) · [TradeIn.ini](TradeIn.ini)

![Weapon wheel value and two gun shop offers for the Scorpio Akulus and Survival Knife](assets/TradeIn-Cover.jpg)

A spare **Survival Knife** is worth **$110** with the default settings. Find a shop offering **+50% on Blades** and the same knife brings **$165**.

TradeIn lets you sell weapons you carry in GTA 6 Story Mode. Check the value in the weapon wheel, compare shop bonuses on the map and take your pick to the counter. The clerk’s usual buying and customization options stay available.

> [!IMPORTANT]
> **Make a separate manual save before your first sale.** A single press confirms the sale. Removing the mod leaves completed sales in your save.

## In-game screenshots

| 1 · Check the wheel | 2 · Choose Sell weapons |
|---|---|
| [![Survival Knife selected on the weapon wheel, value $110](assets/screenshots/01-Weapon-Wheel.jpg)](assets/screenshots/01-Weapon-Wheel.jpg) | [![Sell weapons on X beside Weapons & Mods on Y](assets/screenshots/02-Sell-Weapons.jpg)](assets/screenshots/02-Sell-Weapons.jpg) |

[![The clerk offers $1,050 for the Scorpio Akulus and $110 for the Survival Knife](assets/screenshots/03-Shop-Offers.jpg)](assets/screenshots/03-Shop-Offers.jpg)

The **Survival Knife** shows **$110** on the wheel and at the counter. The selected **Scorpio Akulus** brings **$1,050**. This branch’s **+45%** bonus applies to SMGs only.

## Install

**GTA VI Story Mode 1.0.2.1** on Windows x64 (build 1794606036). Single-player only. Use one ViceHook provider.

1. Make a separate manual save first. Close the game and extract the ZIP.
2. Copy `TradeIn.asi`, `TradeIn.ini` and `Localization\TradeIn` together into **one** folder.
   - **VISE with its ViceHook bridge** — use `plugins` beside the runner EXE. This includes VODKA Continued with VISE. LarpMoreBetter usually uses `bin\plugins`.
   - **Standalone ViceHook** on VODKA, larp or another compatible runner — enable native mods and use the active `mods` folder containing `ViceHook.dll`.
3. Keep your existing INI when updating. Merge the Localization folders. Restart the game and load Story Mode. Highlight a droppable weapon on the wheel. At a gun shop, close the buying menu and face the clerk. Hold LT and press X, or use X or V on the keyboard.

**Load error 1114 or 126?** Check that the selected loader provides ViceHook and that there is only one copy of this ASI. Check `Vise.log` for VISE or `ViceHook.log` for standalone ViceHook after restarting.

Enable the overlay for fallback labels. Keep `%LOCALAPPDATA%\TradeIn`. If a sale looks wrong, check cash and inventory before saving.

**Updating?** The separate **TradeIn.asi** is the same binary as the one in the ZIP. Replace only the ASI to keep your current INI and translations. The plugin can use defaults without an INI and has English and German built in. The ZIP includes the documented INI and all 18 languages. The game, launcher and loader are separate requirements.

## Sell at the counter

Close the weapon wheel and any open purchase menu. Focus on the clerk at a gun shop or a supported pawn shop weapon counter. Choose **Sell weapons**. The number beside the title shows how many sales the shop can still accept.

| Action | Controller | Keyboard |
|---|---|---|
| Open offers | Hold **LT**, press **X** | **X** or **V** while focused |
| Select an offer | D-pad or left stick up/down | **↑** or **↓** |
| Sell the highlighted weapon | Tap **A** once | Press **Enter** once |
| Back | **B** | **Esc** or **Backspace** |

If the clerk already uses **X**, press **V** on the keyboard. **Y** keeps the regular shop action. Check the final price before you confirm. If the offer changes, review it and press again. Holding the button won't sell another weapon.

**A** or **Enter** immediately starts removing the selected weapon. As soon as the game confirms the removal, TradeIn credits the displayed price once. Wait for the cash update before reloading.

[Open the illustrated controls guide](assets/TradeIn-Guide.jpg)

## What changes the offer?

Found and purchased weapons with the same setup get the same offer. TradeIn starts at **35%** of the model’s price basis. Compatible fitted parts and the active finish add separate premiums. Amounts round to the nearest **$5**. The final offer is capped at **85%** of the applicable basis.

| Default example | Regular offer | Matching +50% bonus |
|---|---:|---:|
| Survival Knife | $110 | $165 |
| Klose K17 | $340 | $510 |
| K17 with heavy barrel | $370 | $555 |
| Same K17 with Abstract Paint Job | $395 | $595 |

**Shop bonuses** rotate daily by default. Each branch picks one of 12 categories and offers an extra **15–50%**. The wheel includes a matching bonus near the shop. Away from the counter it normally shows the regular price. The vehicle loadout wheel can also show values. Carry the weapon to the clerk to sell it.

**Shop limits** are shared by Jason and Lucia on the same inventory. Each branch buys **two weapons per rolling 24 in-game hours**. Sell at 09:00 and 16:00 and those slots return at 09:00 and 16:00 the following day. Look for a clock on the map and a remaining-time hint when a shop reaches its limit. You can still buy or customize weapons there.

[See all prices, including 21 estimates](docs/Prices.md) · [Customize TradeIn](#customize-tradein)

<details>
<summary>How the game price and upgrades affect the offer</summary>

TradeIn uses the model’s lowest regular cash price, with the adjustments and estimates in the price table. It calculates the parts and finish premiums separately. Each adds `rate × cost × basis ÷ (basis + cost)`, where the rate is a fraction. Each positive amount rounds to at least one price step before the cap.

For an eligible legendary Wortham W-10, the default multiplier raises the $290 regular offer to $870 and scales the ceiling with it. A matching 30% shop bonus brings that to $1,130 after rounding. This can exceed the standard model’s purchase price. Other price mods can also change the result.

</details>

## Which weapons can I sell?

- Sell a supported **carried, droppable** weapon belonging to the current character. White pickups and light blue purchased weapons qualify. Mission items, ammunition, stacks of explosives and ambiguous inventory entries are excluded.
- **Legendary variants are protected by default.** Enable `SellLegendaryWeapons=1` to allow a clearly identified, equipped and droppable variant. The default multiplier is **3×**. A gold finish alone does not make an item legendary.
- Some variants share an inventory ID. A paid weapon can remain in the locker. TradeIn blocks another payout for that retained ID, including any variants sharing it.
- **Greyed out?** The entire payout must fit within the **$20,000** cash limit. Check your carried weapons, wallet and the shop timer. If no offer qualifies, the list stays closed.

## Customize TradeIn

Close the game and back up `TradeIn.ini`. Change the values after `=` in the existing `[TradeIn]` section, save the file and restart the game. [TradeIn.ini](TradeIn.ini) explains all 18 settings in English, with defaults, allowed values and examples.

For **four sales per shop in a rolling 12-hour window**, set `SalesPerShop=4` and `WindowHours=12`. Each sale occupies its own slot. When updating, keep your file and add any missing keys you want to change.

## Troubleshooting and removal

- **No option at the counter?** Check `Vise.log` or `ViceHook.log` for `TradeIn 1.0.1:` and `merchant=1`. A wheel value alone does not confirm that sales are available. The plugin checks the game build and required interfaces at startup.
- **No preview?** Some improvised melee weapons have no shop model. You can still sell an eligible weapon at the price in the list.
- **“Hand in … already paid”?** This only applies to a legacy sale. Use it only if you already received the money and still carry that item. It removes that weapon without a second payout.
- **Sale unresolved?** Stop and check your cash and inventory before saving. Removal and payment are separate game operations. If they disagree, load your backup. TradeIn won't retry an uncertain payment. An interrupted sale can keep trading locked. Preserve `%LOCALAPPDATA%\TradeIn`. This history is shared by saves with the same inventory and can outlast a save reload.
- **Uninstall** with the game closed. Remove only `TradeIn.asi`, `TradeIn.ini` and `Localization\TradeIn`. Keep the shared localization folder and your sales history.

## Build and verification

Run `build.cmd` on Windows with Visual Studio C++ x64 Build Tools, a Windows SDK and Python 3.10+ on PATH. It builds and tests the plugin, checks the three price guides and produces `dist\mods` and `dist\release`. Only `dist\mods` contains files to install. The mock loader under `build\test` belongs to the test host.

[Build and test details](docs/Building.md)

The three screenshots show the weapon wheel, the clerk’s sell option and the shop offers. The cover and guide use gameplay screenshots and AI-generated icons.

An independent Story Mode mod by **banane-dev**. Thanks to ViceHook, Kerosene and ScriptHook VI. See [credits and third-party notices](NOTICES.txt).
