#!/usr/bin/env python3
"""One-off: adds the writer's strings (Draftling variant) to every catalog of lang/, after the line
`key.delete`. Running it again changes nothing: a catalog that has `home.write` already is left alone."""
import io
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

STRINGS = {
    "en": {
        "home.write": "Write",
        "writer.projects": "Projects",
        "writer.new-project": "+ New project",
        "writer.new-document": "+ New document",
        "writer.name-project": "New project",
        "writer.name-document": "New document",
        "writer.name-hint-project": "Letters, digits, - and _. Enter with no name picks one.",
        "writer.name-hint-document": "Letters, digits, - and _. Enter with no name creates {name}.",
        "writer.no-card": "No SD card. Insert a FAT32 card to write.",
        "writer.exists": "That name exists already",
        "writer.bad-name": "Only letters, digits, - and _",
        "writer.too-large": "This document is too large to open here (512 KB at most).",
        "writer.failed": "The card could not be read",
        "writer.unsaved": "unsaved",
        "writer.not-saved": "NOT SAVED",
        "key.close": "Close",
        "key.save": "Save",
        "key.create": "Create",
        "selftest.key-left": "Shift + $ (left)",
        "selftest.key-right": "Shift + mic (right)",
    },
    "de": {
        "home.write": "Notiz",
        "writer.projects": "Projekte",
        "writer.new-project": "+ Neues Projekt",
        "writer.new-document": "+ Neues Dokument",
        "writer.name-project": "Neues Projekt",
        "writer.name-document": "Neues Dokument",
        "writer.name-hint-project": "Buchstaben, Ziffern, - und _. Enter ohne Namen wählt einen.",
        "writer.name-hint-document": "Buchstaben, Ziffern, - und _. Enter ohne Namen legt {name} an.",
        "writer.no-card": "Keine SD-Karte. Zum Schreiben eine FAT32-Karte einlegen.",
        "writer.exists": "Den Namen gibt es schon",
        "writer.bad-name": "Nur Buchstaben, Ziffern, - und _",
        "writer.too-large": "Das Dokument ist zu groß zum Öffnen (höchstens 512 KB).",
        "writer.failed": "Die Karte ließ sich nicht lesen",
        "writer.unsaved": "ungesichert",
        "writer.not-saved": "NICHT GESICHERT",
        "key.close": "Fertig",
        "key.save": "Sichern",
        "key.create": "Anlegen",
        "selftest.key-left": "Umschalt + $ (links)",
        "selftest.key-right": "Umschalt + Mikro (rechts)",
    },
    "fr": {
        "home.write": "Notes",
        "writer.projects": "Projets",
        "writer.new-project": "+ Nouveau projet",
        "writer.new-document": "+ Nouveau document",
        "writer.name-project": "Nouveau projet",
        "writer.name-document": "Nouveau document",
        "writer.name-hint-project": "Lettres, chiffres, - et _. Entrée sans nom en choisit un.",
        "writer.name-hint-document": "Lettres, chiffres, - et _. Entrée sans nom crée {name}.",
        "writer.no-card": "Pas de carte SD. Insérez une carte FAT32 pour écrire.",
        "writer.exists": "Ce nom existe déjà",
        "writer.bad-name": "Lettres, chiffres, - et _ seulement",
        "writer.too-large": "Document trop grand pour être ouvert ici (512 Ko au plus).",
        "writer.failed": "Impossible de lire la carte",
        "writer.unsaved": "non enregistré",
        "writer.not-saved": "NON ENREGISTRÉ",
        "key.close": "Fermer",
        "key.save": "Garder",
        "key.create": "Créer",
        "selftest.key-left": "Maj + $ (gauche)",
        "selftest.key-right": "Maj + micro (droite)",
    },
    "cs": {
        "home.write": "Psát",
        "writer.projects": "Projekty",
        "writer.new-project": "+ Nový projekt",
        "writer.new-document": "+ Nový dokument",
        "writer.name-project": "Nový projekt",
        "writer.name-document": "Nový dokument",
        "writer.name-hint-project": "Písmena, číslice, - a _. Enter bez názvu jeden vybere.",
        "writer.name-hint-document": "Písmena, číslice, - a _. Enter bez názvu vytvoří {name}.",
        "writer.no-card": "Chybí SD karta. Vložte kartu FAT32.",
        "writer.exists": "Takový název už existuje",
        "writer.bad-name": "Jen písmena, číslice, - a _",
        "writer.too-large": "Dokument je příliš velký (nejvýše 512 KB).",
        "writer.failed": "Kartu nelze přečíst",
        "writer.unsaved": "neuloženo",
        "writer.not-saved": "NEULOŽENO",
        "key.close": "Zavřít",
        "key.save": "Uložit",
        "key.create": "Vytvořit",
        "selftest.key-left": "Shift + $ (vlevo)",
        "selftest.key-right": "Shift + mikrofon (vpravo)",
    },
    "sk": {
        "home.write": "Písať",
        "writer.projects": "Projekty",
        "writer.new-project": "+ Nový projekt",
        "writer.new-document": "+ Nový dokument",
        "writer.name-project": "Nový projekt",
        "writer.name-document": "Nový dokument",
        "writer.name-hint-project": "Písmená, číslice, - a _. Enter bez názvu jeden vyberie.",
        "writer.name-hint-document": "Písmená, číslice, - a _. Enter bez názvu vytvorí {name}.",
        "writer.no-card": "Chýba SD karta. Vložte kartu FAT32.",
        "writer.exists": "Taký názov už existuje",
        "writer.bad-name": "Len písmená, číslice, - a _",
        "writer.too-large": "Dokument je príliš veľký (najviac 512 KB).",
        "writer.failed": "Kartu nemožno prečítať",
        "writer.unsaved": "neuložené",
        "writer.not-saved": "NEULOŽENÉ",
        "key.close": "Zavrieť",
        "key.save": "Uložiť",
        "key.create": "Vytvoriť",
        "selftest.key-left": "Shift + $ (vľavo)",
        "selftest.key-right": "Shift + mikrofón (vpravo)",
    },
}


def main():
    for code, strings in STRINGS.items():
        path = os.path.join(ROOT, "lang", code + ".toml")
        with io.open(path, encoding="utf-8", newline="") as f:
            text = f.read()
        if "\nhome.write" in text:
            print(code, "already has the writer's strings")
            continue
        newline = "\r\n" if "\r\n" in text else "\n"
        lines = text.split(newline)
        at = next(i for i, l in enumerate(lines) if l.startswith("key.delete"))
        block = ["# Draftling variant: the writer"] + [f'{k} = "{v}"' for k, v in strings.items()]
        lines[at + 1:at + 1] = block
        with io.open(path, "w", encoding="utf-8", newline="") as f:
            f.write(newline.join(lines))
        print(code, "added", len(strings))


if __name__ == "__main__":
    main()
