"""Verify the documented default offers against the offline C++ simulation."""
import argparse
import csv
from itertools import groupby
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
FAMILIES = ("Pistols", "Revolvers", "SMG", "Assault", "Rifles", "Shotguns",
            "Sniper", "MG", "Launchers", "Special", None, "Blades", "Clubs")
PAGES = {
    "en": ("Prices.md", "Resale prices", "Model | Game price | Basis | Standard | +50% | Test with extras",
           "Default offers in GTA dollars for build 1794606036. The standard and +50% columns show the same unmodified weapon, with the highest shop bonus in the second column of offers.",
           "The basis is the price used for resale. An em dash means there is no cash price. ≈ marks an estimate for the Coil Shocker and 20 melee models. The K17 MCD, Moreland 850 and Mediator use lower shop prices where applicable.",
           "The last column tests the most expensive option in each slot together with a 50% bonus. Some combinations may be impossible in play. Numbers in parentheses distinguish models that share a name."),
    "de": ("Preisliste.md", "Verkaufspreise", "Modell | Spielwert | Basis | Normal | +50 % | Test mit Extras",
           "Angebote in GTA-Dollar bei Standardeinstellungen für Build 1794606036. Normal und +50 % zeigen dieselbe unveränderte Waffe ohne und mit dem höchsten Filialbonus.",
           "Die Basis ist der für den Ankauf angesetzte Preis. Ein Strich steht für einen fehlenden Barpreis. ≈ kennzeichnet eine Schätzung für den Coil Shocker und 20 Nahkampfmodelle. Bei K17 MCD, Moreland 850 und Mediator zählen gegebenenfalls niedrigere Ladenpreise.",
           "Die letzte Spalte kombiniert die teuerste Option je Platz mit 50 % Bonus. Manche Kombinationen schließen sich im Spiel aus. Zahlen in Klammern unterscheiden gleichnamige Modelle."),
    "fr": ("Prix.md", "Prix de reprise", "Modèle | Prix du jeu | Base | Normal | +50 % | Test avec options",
           "Offres par défaut en dollars du jeu pour la version 1794606036. Les colonnes Normal et +50 % comparent la même arme sans modifications, avec et sans la prime maximale du magasin.",
           "La base sert à calculer la reprise. Un tiret indique l’absence de prix en espèces. Le signe ≈ désigne une estimation pour le Coil Shocker et 20 modèles de mêlée. Pour le K17 MCD, le Moreland 850 et le Mediator, le calcul tient compte de prix plus bas en magasin.",
           "La dernière colonne combine l’option la plus chère de chaque emplacement et une prime de 50 %. Certaines combinaisons sont impossibles en jeu. Les numéros entre parenthèses distinguent les modèles de même nom."),
}
TOOLS = {
    "de": ("Klauenhammer", "Fäustel", "Holzhammer", "Rohr", "Rohrzange", "Schaufel",
           "Vorschlaghammer", "Spaten", "Drehmomentschlüssel", "Schraubenschlüssel"),
    "fr": ("Marteau arrache-clou", "Massette", "Maillet", "Tuyau", "Clé à griffe", "Pelle",
           "Masse", "Bêche", "Clé dynamométrique", "Clé"),
}
NAMES = ("Claw Hammer", "Club Hammer", "Mallet", "Pipe", "Pipe Wrench", "Shovel",
         "Sledgehammer", "Spade", "Torque Wrench", "Wrench")


def locale(lang):
    text = (ROOT / f"locales/{lang}.ini").read_text(encoding="utf-8-sig")
    return dict(line.split("=", 1) for line in text.splitlines() if line.startswith(("Item", "Family")))


def report(rows, lang, version):
    strings = locale(lang)
    labels = {name: strings[key] for key, name in locale("en").items() if key.startswith("Item")}
    labels.update(zip(NAMES, TOOLS.get(lang, NAMES)))
    sep = {"en": ",", "de": ".", "fr": "\u202f"}[lang]

    def name(row):
        model, _, number = row["Model"].partition(" #")
        return labels.get(model, model) + (f" ({number})" if number else "")

    def money(amount):
        return f"{amount:,}".replace(",", sep) if amount else "—"

    filename, title, columns, *notes = PAGES[lang]
    lines = [f"# TradeIn {version} · {title}", "",
             "[English](Prices.md) · [Deutsch](Preisliste.md) · [Français](Prix.md)", "",
             *[f"- {note}" for note in notes]]
    ordered = sorted(rows, key=lambda row: (int(row["Family"]), int(row["Basis"]), name(row)))
    estimates = 0
    for family, group in groupby(ordered, lambda row: int(row["Family"])):
        lines += ["", "## " + strings["Family" + FAMILIES[family]], "",
                  f"| {columns} |", "|---|---:|---:|---:|---:|---:|"]
        for row in group:
            raw, base, price, promo, high = (int(row[k]) for k in ("Raw", "Basis", "Plain", "Plain50", "All50"))
            estimate = not raw or row["ID"] == "f591e1d5"
            estimates += estimate
            assert estimate or base <= raw
            assert 0 < price <= promo <= high and high * 100 <= base * 85, row
            basis = ("≈ " if estimate else "") + money(base)
            cells = (name(row), money(raw), basis, money(price), money(promo), money(high))
            lines.append("| " + " | ".join(cells) + " |")
    assert estimates == 21
    return ROOT / "docs" / filename, "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--update", action="store_true", help="Regenerate the three price guides")
    update = parser.parse_args().update
    with (ROOT / "build/test/prices.tsv").open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream, delimiter="\t"))
    assert len(rows) == len({row["ID"] for row in rows}) == 90
    version = re.search(r'"FileVersion",\s*"([\d.]+)', (ROOT / "src/version.rc").read_text(encoding="utf-8"))[1]
    for lang in PAGES:
        file, text = report(rows, lang, version)
        if update:
            file.write_text(text, encoding="utf-8", newline="\n")
        elif file.read_text(encoding="utf-8") != text:
            raise SystemExit(f"Review changes to {file.name} with tools/prices_report.py --update")
    print("Default prices OK: 90 models, 21 estimates, no cap violations, EN/DE/FR.")


if __name__ == "__main__":
    main()
