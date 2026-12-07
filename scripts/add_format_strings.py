#!/usr/bin/env python3
"""One-off (Draftling variant): the words of the card format in every catalog of lang/. A key that is there is
replaced (writer.no-card got new words), a key that is missing is added after `key.create`. Running it again
changes nothing."""
import io
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

STRINGS = {
    "en": {
        "writer.no-card": "No SD card, or one the device cannot read. Insert a FAT32 card, or format this one.",
        "writer.format-title": "Format card",
        "writer.format-warn": "Formatting erases EVERYTHING on the card: documents, photos, settings and logs. The card becomes FAT32. Erase to go on, Back to stop.",
        "writer.format-confirm": "Really erase the whole card? This cannot be undone. Erase to format now.",
        "writer.formatting": "Formatting the card. On a large card this takes a minute or two. Do not remove it.",
        "writer.formatted": "Card formatted",
        "writer.format-failed": "Formatting failed: no card, or it refused",
        "key.format": "Format",
        "key.erase": "Erase",
    },
    "de": {
        "writer.no-card": "Keine SD-Karte, oder eine, die das Gerät nicht lesen kann. FAT32-Karte einlegen oder diese formatieren.",
        "writer.format-title": "Karte formatieren",
        "writer.format-warn": "Formatieren löscht ALLES auf der Karte: Dokumente, Fotos, Einstellungen und Protokolle. Die Karte wird FAT32. Löschen zum Weitermachen, Zurück zum Abbrechen.",
        "writer.format-confirm": "Wirklich die ganze Karte löschen? Das lässt sich nicht rückgängig machen. Löschen formatiert jetzt.",
        "writer.formatting": "Die Karte wird formatiert. Bei einer großen Karte dauert das ein bis zwei Minuten. Nicht herausnehmen.",
        "writer.formatted": "Karte formatiert",
        "writer.format-failed": "Formatieren fehlgeschlagen",
        "key.format": "Formatieren",
        "key.erase": "Löschen",
    },
    "fr": {
        "writer.no-card": "Pas de carte SD, ou une carte illisible. Insérez une carte FAT32, ou formatez celle-ci.",
        "writer.format-title": "Formater la carte",
        "writer.format-warn": "Le formatage efface TOUT sur la carte : documents, photos, réglages et journaux. La carte devient FAT32. Effacer pour continuer, Retour pour arrêter.",
        "writer.format-confirm": "Vraiment effacer toute la carte ? C'est irréversible. Effacer formate maintenant.",
        "writer.formatting": "Formatage de la carte. Sur une grande carte, cela prend une à deux minutes. Ne la retirez pas.",
        "writer.formatted": "Carte formatée",
        "writer.format-failed": "Échec du formatage",
        "key.format": "Formater",
        "key.erase": "Effacer",
    },
    "cs": {
        "writer.no-card": "Chybí SD karta, nebo ji nelze přečíst. Vložte kartu FAT32, nebo tuto naformátujte.",
        "writer.format-title": "Formátovat kartu",
        "writer.format-warn": "Formátování smaže na kartě VŠE: dokumenty, fotky, nastavení i záznamy. Karta bude FAT32. Smazat pokračuje, Zpět ruší.",
        "writer.format-confirm": "Opravdu smazat celou kartu? Nelze vrátit zpět. Smazat ji teď naformátuje.",
        "writer.formatting": "Karta se formátuje. U velké karty to trvá minutu až dvě. Nevyjímejte ji.",
        "writer.formatted": "Karta naformátována",
        "writer.format-failed": "Formátování selhalo",
        "key.format": "Formátovat",
        "key.erase": "Smazat",
    },
    "sk": {
        "writer.no-card": "Chýba SD karta, alebo ju nemožno prečítať. Vložte kartu FAT32, alebo túto naformátujte.",
        "writer.format-title": "Formátovať kartu",
        "writer.format-warn": "Formátovanie zmaže na karte VŠETKO: dokumenty, fotky, nastavenia aj záznamy. Karta bude FAT32. Vymazať pokračuje, Späť ruší.",
        "writer.format-confirm": "Naozaj zmazať celú kartu? Nedá sa to vrátiť. Vymazať ju teraz naformátuje.",
        "writer.formatting": "Karta sa formátuje. Pri veľkej karte to trvá minútu až dve. Nevyberajte ju.",
        "writer.formatted": "Karta naformátovaná",
        "writer.format-failed": "Formátovanie zlyhalo",
        "key.format": "Formátovať",
        "key.erase": "Vymazať",
    },
}


def main():
    for code, strings in STRINGS.items():
        path = os.path.join(ROOT, "lang", code + ".toml")
        with io.open(path, encoding="utf-8", newline="") as f:
            text = f.read()
        newline = "\r\n" if "\r\n" in text else "\n"
        lines = text.split(newline)
        changed = 0
        for key, value in strings.items():
            entry = f'{key} = "{value}"'
            pattern = re.compile(r"^" + re.escape(key) + r"\s*=")
            at = next((i for i, l in enumerate(lines) if pattern.match(l)), None)
            if at is not None:
                if lines[at] != entry:
                    lines[at] = entry
                    changed += 1
                continue
            anchor = next(i for i, l in enumerate(lines) if l.startswith("key.create"))
            lines.insert(anchor + 1, entry)
            changed += 1
        with io.open(path, "w", encoding="utf-8", newline="") as f:
            f.write(newline.join(lines))
        print(code, "changed", changed)


if __name__ == "__main__":
    main()
