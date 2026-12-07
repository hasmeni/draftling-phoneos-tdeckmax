#!/usr/bin/env python3
"""One-off (Draftling variant): the agenda's words in every device catalog (lang/*.toml), after `key.create`.
A key that is there is replaced, except the keys in KEEP, which are only added when missing (they may be
Phone OS's own). Running it again changes nothing."""
import io
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

KEEP = {"key.refresh"}

STRINGS = {
    "en": {
        "home.agenda": "Agenda",
        "agenda.title": "Agenda",
        "agenda.today": "Today",
        "agenda.tomorrow": "Tomorrow",
        "agenda.countdown": "{title} (in {n} d)",
        "agenda.nothing": "Nothing in the next 14 days.",
        "agenda.no-time": "The date is not known yet. It comes from the mobile network, a GPS fix, or the internet while Wi-Fi is joined to your network.",
        "agenda.no-files": "No calendars yet. Put .ics files (exported from Google, iCloud or Outlook) or .txt event lists in the folder calendar on the card. A line of a list reads: 2026-12-24 18:00 Dinner",
        "agenda.not-understood": "Lines not understood in the event lists: {n}",
        "key.refresh": "Refresh",
    },
    "de": {
        "home.agenda": "Termine",
        "agenda.title": "Termine",
        "agenda.today": "Heute",
        "agenda.tomorrow": "Morgen",
        "agenda.countdown": "{title} (in {n} T)",
        "agenda.nothing": "Nichts in den nächsten 14 Tagen.",
        "agenda.no-time": "Das Datum ist noch nicht bekannt. Es kommt vom Mobilfunknetz, von GPS oder aus dem Internet, solange das WLAN mit Ihrem Netz verbunden ist.",
        "agenda.no-files": "Noch keine Kalender. .ics-Dateien (Export aus Google, iCloud oder Outlook) oder .txt-Terminlisten in den Ordner calendar auf der Karte legen. Eine Zeile einer Liste lautet: 2026-12-24 18:00 Essen",
        "agenda.not-understood": "Nicht verstandene Zeilen in den Terminlisten: {n}",
        "key.refresh": "Neu laden",
    },
    "fr": {
        "home.agenda": "Agenda",
        "agenda.title": "Agenda",
        "agenda.today": "Aujourd'hui",
        "agenda.tomorrow": "Demain",
        "agenda.countdown": "{title} (dans {n} j)",
        "agenda.nothing": "Rien dans les 14 prochains jours.",
        "agenda.no-time": "La date n'est pas encore connue. Elle vient du réseau mobile, du GPS ou d'internet quand le Wi-Fi est connecté à votre réseau.",
        "agenda.no-files": "Pas encore de calendrier. Mettez des fichiers .ics (export de Google, iCloud ou Outlook) ou des listes .txt dans le dossier calendar de la carte. Une ligne de liste : 2026-12-24 18:00 Dîner",
        "agenda.not-understood": "Lignes non comprises dans les listes : {n}",
        "key.refresh": "Actualiser",
    },
    "cs": {
        "home.agenda": "Diář",
        "agenda.title": "Diář",
        "agenda.today": "Dnes",
        "agenda.tomorrow": "Zítra",
        "agenda.countdown": "{title} (za {n} d)",
        "agenda.nothing": "Nic v příštích 14 dnech.",
        "agenda.no-time": "Datum zatím není známé. Přijde z mobilní sítě, z GPS nebo z internetu, když je Wi-Fi připojeno k vaší síti.",
        "agenda.no-files": "Zatím žádné kalendáře. Vložte soubory .ics (export z Googlu, iCloudu nebo Outlooku) nebo seznamy .txt do složky calendar na kartě. Řádek seznamu: 2026-12-24 18:00 Večeře",
        "agenda.not-understood": "Nepochopené řádky v seznamech: {n}",
        "key.refresh": "Obnovit",
    },
    "sk": {
        "home.agenda": "Diár",
        "agenda.title": "Diár",
        "agenda.today": "Dnes",
        "agenda.tomorrow": "Zajtra",
        "agenda.countdown": "{title} (o {n} d)",
        "agenda.nothing": "Nič v najbližších 14 dňoch.",
        "agenda.no-time": "Dátum zatiaľ nie je známy. Príde z mobilnej siete, z GPS alebo z internetu, keď je Wi-Fi pripojené k vašej sieti.",
        "agenda.no-files": "Zatiaľ žiadne kalendáre. Vložte súbory .ics (export z Googlu, iCloudu alebo Outlooku) alebo zoznamy .txt do priečinka calendar na karte. Riadok zoznamu: 2026-12-24 18:00 Večera",
        "agenda.not-understood": "Nepochopené riadky v zoznamoch: {n}",
        "key.refresh": "Obnoviť",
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
                if key not in KEEP and lines[at] != entry:
                    lines[at] = entry
                    changed += 1
                continue
            anchor = next(i for i, l in enumerate(lines) if l.startswith("key.create"))
            lines.insert(anchor + 1, entry)
            changed += 1
        with io.open(path, "w", encoding="utf-8", newline="") as f:
            f.write(newline.join(lines))
        print(code, "agenda changed", changed)


if __name__ == "__main__":
    main()
