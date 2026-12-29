# TradeIn · Waffen beim Händler verkaufen in GTA VI

[**Version 1.0.1 herunterladen (ZIP)**](https://github.com/banane-dev/GTA6-TradeIn-Sell-Weapons/releases/download/v1.0.1/TradeIn-1.0.1-VODKA.zip) · [Nur ASI](https://github.com/banane-dev/GTA6-TradeIn-Sell-Weapons/releases/download/v1.0.1/TradeIn.asi) · [TradeIn.ini](https://github.com/banane-dev/GTA6-TradeIn-Sell-Weapons/releases/download/v1.0.1/TradeIn.ini) · [Versionshinweise](https://github.com/banane-dev/GTA6-TradeIn-Sell-Weapons/releases/tag/v1.0.1)

**Story-Modus** · [English](../README.md) · [Français](Francais.md) · [Preise aller 90 Modelle](Preisliste.md) · [Einstellungen](#tradein-anpassen)

![Wert im Waffenrad und Angebote für Scorpio Akulus und Survival Knife im Waffenladen](../assets/TradeIn-Cover.jpg)

Ein **Survivalmesser** bringt normalerweise **110 GTA-Dollar**. Bietet eine Filiale **+50 % auf Klingen**, zahlt sie dir für dasselbe Messer **165 GTA-Dollar**. Mit TradeIn siehst du den Wert im Waffenrad und kannst auf der Karte nach passenden Angeboten suchen.

> [!IMPORTANT]
> **Lege vor dem ersten Verkauf einen separaten manuellen Spielstand an.** Ein Tastendruck genügt zum Verkauf. Gespeicherte Verkäufe bleiben nach der Deinstallation bestehen.

## Aufnahmen aus dem Spiel

| 1 · Wert im Waffenrad prüfen | 2 · Waffen verkaufen wählen |
|---|---|
| [![Survivalmesser im Waffenrad mit einem Wert von 110 GTA-Dollar](../assets/screenshots/01-Weapon-Wheel.jpg)](../assets/screenshots/01-Weapon-Wheel.jpg) | [![Waffen verkaufen mit X neben dem Kaufmenü auf Y](../assets/screenshots/02-Sell-Weapons.jpg)](../assets/screenshots/02-Sell-Weapons.jpg) |

[![Angebote für den Scorpio Akulus und das Survivalmesser am Tresen](../assets/screenshots/03-Shop-Offers.jpg)](../assets/screenshots/03-Shop-Offers.jpg)

Für das **Survivalmesser** zeigt das Waffenrad **110 GTA-Dollar** an. Genau diesen Preis bietet die Händlerin. Für den ausgewählten **Scorpio Akulus** bietet sie **1.050 GTA-Dollar**. Die **+45 %** gelten hier nur für Maschinenpistolen.

## Installation

**GTA VI Story-Modus 1.0.2.1** für Windows x64 (Build 1794606036). Nur Einzelspieler. Verwende genau eine ViceHook-Variante.

1. Lege zuerst einen separaten manuellen Spielstand an. Schließe das Spiel und entpacke die ZIP-Datei.
2. Kopiere `TradeIn.asi`, `TradeIn.ini` und `Localization\TradeIn` zusammen in **einen** Ordner.
   - **VISE mit ViceHook-Brücke** — nutze `plugins` neben der EXE des Runners. Das gilt auch für VODKA Continued mit VISE. Bei LarpMoreBetter ist es meist `bin\plugins`.
   - **Eigenständiges ViceHook** bei VODKA, larp oder einem kompatiblen Runner — aktiviere native Mods und nutze den aktiven `mods`-Ordner mit `ViceHook.dll`.
3. Behalte beim Update deine INI. Führe die Localization-Ordner zusammen. Starte das Spiel neu und lade den Story-Modus. Markiere im Waffenrad eine ablegbare Waffe. Schließe im Waffenladen das Kaufmenü und sieh den Verkäufer an. Halte LT und drücke X, auf der Tastatur X oder V.

**Ladefehler 1114 oder 126?** Prüfe, ob der gewählte Loader ViceHook bereitstellt und die ASI nur einmal installiert ist. Prüfe nach dem Neustart `Vise.log` bei VISE oder `ViceHook.log` bei eigenständigem ViceHook.

Aktiviere das Overlay für Ersatzhinweise. Behalte `%LOCALAPPDATA%\TradeIn`. Prüfe bei Unstimmigkeiten Bargeld und Inventar vor dem Speichern.

Die einzelne **TradeIn.asi** ist identisch mit der Datei im ZIP. Für ein Update kannst du nur die ASI ersetzen und deine Einstellungen behalten. Ohne INI gelten die Standardwerte. Englisch und Deutsch sind eingebaut. Das ZIP enthält die kommentierte INI und alle 18 Sprachdateien.

## Am Tresen

Schließe Waffenrad und Kaufmenü. Fokussiere den Mitarbeiter im Waffenladen oder am unterstützten Waffentresen eines Pfandhauses. In der Angebotsliste zeigt **Waffen verkaufen** die Zahl der freien Plätze.

| Aktion | Controller | Tastatur |
|---|---|---|
| Angebote öffnen | **LT** halten und **X** drücken | **X** oder **V** bei fokussiertem Händler |
| Auswählen | Steuerkreuz oder linker Stick hoch/runter | **↑** oder **↓** |
| Markierte Waffe verkaufen | Einmal **A** | Einmal **Eingabe** |
| Zurück | **B** | **Esc** oder **Rücktaste** |

**Y** bleibt für den Einkauf reserviert. Belegt der Händler **X** schon mit einer anderen Aktion, verwende **V**. Prüfe den Preis vor der Bestätigung. Ändert er sich gerade, bestätige das neue Angebot erneut. Halten löst keinen zweiten Verkauf aus.

Mit **A** oder **Eingabe** startet sofort die Entfernung der gewählten Waffe. Sobald das Spiel sie bestätigt, schreibt dir TradeIn den angezeigten Betrag einmal gut. Warte vor dem Neuladen auf die Gutschrift. [Illustrierte Bedienung auf Englisch](../assets/TradeIn-Guide.jpg)

## Preise und Filialen

- Händler zahlen zunächst **35 %** der Preisbasis. Passende montierte Teile und die aktive Lackierung erhöhen das Angebot getrennt. Es wird in Schritten zu 5 GTA-Dollar gerundet. Die Obergrenze liegt bei **85 %** der jeweiligen Basis.
- Eine Klose K17 bringt **340** GTA-Dollar, mit schwerem Lauf **370** und zusätzlich mit „Abstract Paint Job“ **395**. Bei einem passenden Bonus von 50 % sind es mit beiden Extras **595**. Die [Preisliste](Preisliste.md) kennzeichnet 21 geschätzte Preisgrundlagen.
- Standardmäßig wechselt der Bonus pro Filiale täglich. Eine von zwölf Kategorien bringt **15 bis 50 %** mehr. In unmittelbarer Nähe berücksichtigt das Waffenrad den Bonus. Das Ausrüstungsrad am Fahrzeug dient nur der Wertanzeige. Nimm die Waffe zum Händler mit.
- Pro Filiale sind **zwei Verkäufe in 24 Spielstunden** möglich. Jeder Platz wird einzeln wieder frei. Jason und Lucia teilen sich das Limit desselben Inventars. Die Uhr am Kartensymbol und ein Hinweis mit Restzeit zeigen die Pause an. Einkaufen und Umbauen bleiben möglich.

## Was kann ich verkaufen?

Verkaufen kannst du getragene, ablegbare Fundwaffen und gekaufte Waffen deiner aktuellen Figur. Bei gleicher Ausstattung erhalten beide denselben Preis. Missionsgegenstände, Munition, gestapelte Sprengmittel und uneindeutige Einträge bleiben ausgeschlossen.

**Legendäre Varianten sind geschützt.** Mit `SellLegendaryWeapons=1` gibst du eindeutig ausgerüstete, ablegbare Varianten frei. `LegendaryMultiplier=3.0` verdreifacht den gerundeten Grundwert vor dem Filialbonus. Teilen sich Varianten einen Eintrag, kann die Auszahlung auch für die anderen Varianten gesperrt bleiben, wenn der Eintrag im Waffenschrank erhalten bleibt.

## TradeIn anpassen

Beende das Spiel und sichere `TradeIn.ini`. Ändere im Abschnitt `[TradeIn]` die Werte hinter `=`, speichere die Datei und starte das Spiel neu. In [TradeIn.ini](../TradeIn.ini) stehen die englischen Erklärungen zu allen 18 Optionen mit Standardwerten, Wertebereichen und Beispielen.

Für **vier Verkäufe je Filiale in zwölf Spielstunden** setzt du `SalesPerShop=4` und `WindowHours=12`. Jeder Platz wird einzeln frei. Mit `Language=de` stellst du die Mod auf Deutsch. Originale Gegenstandsnamen folgen der Spielsprache.

## Hilfe und Deinstallation

- **Verkauf grau?** Prüfe, ob die ganze Auszahlung ins Bargeld passt. Genau **20.000 GTA-Dollar** sind erlaubt. Prüfe außerdem das Filiallimit und ob du die Waffe ablegen kannst.
- **Option fehlt?** Suche in `Vise.log` oder `ViceHook.log` nach `TradeIn 1.0.1:` und `merchant=1`. Manche Waffen haben kein Vorschaumodell. Du kannst sie zum angezeigten Preis verkaufen, wenn der Eintrag auswählbar ist.
- **„Abgeben – bereits bezahlt“?** Das betrifft nur ältere Buchungen. Nutze den Eintrag nur, wenn du den Betrag schon erhalten hast und die Waffe noch trägst. Dafür gibt es keine weitere Gutschrift.
- **Verkauf ungeklärt?** Prüfe Bargeld und Inventar vor dem Speichern. Lade bei Abweichungen den früheren Spielstand. Entnahme und Gutschrift erfolgen getrennt. Die Mod wiederholt eine unklare Auszahlung nicht automatisch. Die Historie unter `%LOCALAPPDATA%\TradeIn` gilt für Spielstände mit derselben Inventar-ID und kann den Ankauf nach einem Abbruch sperren. Bewahre sie auf.
- **Deinstallation** · Beende das Spiel und entferne nur `TradeIn.asi`, `TradeIn.ini` und `Localization\TradeIn`.

Die drei Spielaufnahmen zeigen Waffenrad, Verkaufsoption und Preise. Titelbild und Anleitung kombinieren Spielaufnahmen mit KI-generierten Symbolen.

Von **banane-dev** · [Build und Tests](Building.md) · [Quellen und Lizenzhinweise](../NOTICES.txt)
