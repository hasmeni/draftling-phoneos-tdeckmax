#!/usr/bin/env python3
"""One-off (Draftling variant): the words of the file manager. Device catalogs (lang/*.toml) get the two lines of
the Wi-Fi screen after `key.create`; the page's catalogs (lang/web/*.toml) get the file manager's words after
`web.files.unused-32` and the page's title. A key that is there is replaced. Running it again changes nothing."""
import io
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

DEVICE = {
    "en": {"wifi.web-password": "Page password: {password}", "wifi.page-name": "or http://{name}",
           "wifi.on-charging": "Stays on while charging"},
    "de": {"wifi.web-password": "Seitenpasswort: {password}", "wifi.page-name": "oder http://{name}",
           "wifi.on-charging": "Bleibt beim Laden an"},
    "fr": {"wifi.web-password": "Mot de passe de la page : {password}", "wifi.page-name": "ou http://{name}",
           "wifi.on-charging": "Reste allumé pendant la charge"},
    "cs": {"wifi.web-password": "Heslo stránky: {password}", "wifi.page-name": "nebo http://{name}",
           "wifi.on-charging": "Při nabíjení zůstává zapnuto"},
    "sk": {"wifi.web-password": "Heslo stránky: {password}", "wifi.page-name": "alebo http://{name}",
           "wifi.on-charging": "Pri nabíjaní zostáva zapnuté"},
}

WEB = {
    "en": {
        "web.title": "Draftling",
        "web.files.rename": "Rename",
        "web.files.new-folder": "New folder",
        "web.files.prompt-rename": "New name (letters, digits, - and _):",
        "web.files.prompt-folder": "Name of the new folder (letters, digits, - and _):",
        "web.files.uploading": "Uploading {name}: {percent}%",
        "web.files.uploaded": "{name} uploaded",
        "web.files.downloading": "Downloading {name}: {percent}%",
        "web.files.too-long": "The name or the path is too long (64 characters at most)",
        "web.tab.write": "Write",
        "web.write.project": "Project",
        "web.write.document": "Document",
        "web.write.new-project": "+ Project",
        "web.write.new-document": "+ Document",
        "web.write.prompt-project": "Name of the new project (letters, digits, - and _, up to 20):",
        "web.write.prompt-document": "Name of the new document (.md is added when there is no ending):",
        "web.write.bad-name": "That name cannot be used: letters, digits, - and _ only, and not too long",
        "web.write.font": "Font",
        "web.write.font-sans": "Sans-serif",
        "web.write.font-serif": "Serif",
        "web.write.font-mono": "Typewriter",
        "web.write.preview": "Preview",
        "web.write.edit": "Edit",
        "web.write.save": "Save",
        "web.write.saving": "Saving...",
        "web.write.saved": "Saved",
        "web.write.unsaved": "Unsaved changes",
        "web.write.failed": "NOT SAVED",
        "web.write.loading": "Loading...",
        "web.write.empty": "This project has no documents yet: + Document makes one.",
    },
    "de": {
        "web.title": "Draftling",
        "web.files.rename": "Umbenennen",
        "web.files.new-folder": "Neuer Ordner",
        "web.files.prompt-rename": "Neuer Name (Buchstaben, Ziffern, - und _):",
        "web.files.prompt-folder": "Name des neuen Ordners (Buchstaben, Ziffern, - und _):",
        "web.files.uploading": "{name} wird hochgeladen: {percent} %",
        "web.files.uploaded": "{name} hochgeladen",
        "web.files.downloading": "{name} wird geladen: {percent} %",
        "web.files.too-long": "Name oder Pfad ist zu lang (höchstens 64 Zeichen)",
        "web.tab.write": "Schreiben",
        "web.write.project": "Projekt",
        "web.write.document": "Dokument",
        "web.write.new-project": "+ Projekt",
        "web.write.new-document": "+ Dokument",
        "web.write.prompt-project": "Name des neuen Projekts (Buchstaben, Ziffern, - und _, bis 20):",
        "web.write.prompt-document": "Name des neuen Dokuments (.md wird ergänzt, wenn die Endung fehlt):",
        "web.write.bad-name": "Dieser Name geht nicht: nur Buchstaben, Ziffern, - und _, nicht zu lang",
        "web.write.font": "Schrift",
        "web.write.font-sans": "Serifenlos",
        "web.write.font-serif": "Serifen",
        "web.write.font-mono": "Schreibmaschine",
        "web.write.preview": "Vorschau",
        "web.write.edit": "Bearbeiten",
        "web.write.save": "Sichern",
        "web.write.saving": "Wird gesichert...",
        "web.write.saved": "Gesichert",
        "web.write.unsaved": "Ungesicherte Änderungen",
        "web.write.failed": "NICHT GESICHERT",
        "web.write.loading": "Wird geladen...",
        "web.write.empty": "Dieses Projekt hat noch keine Dokumente: + Dokument legt eins an.",
    },
    "fr": {
        "web.title": "Draftling",
        "web.files.rename": "Renommer",
        "web.files.new-folder": "Nouveau dossier",
        "web.files.prompt-rename": "Nouveau nom (lettres, chiffres, - et _) :",
        "web.files.prompt-folder": "Nom du nouveau dossier (lettres, chiffres, - et _) :",
        "web.files.uploading": "Envoi de {name} : {percent} %",
        "web.files.uploaded": "{name} envoyé",
        "web.files.downloading": "Téléchargement de {name} : {percent} %",
        "web.files.too-long": "Le nom ou le chemin est trop long (64 caractères au plus)",
        "web.tab.write": "Écrire",
        "web.write.project": "Projet",
        "web.write.document": "Document",
        "web.write.new-project": "+ Projet",
        "web.write.new-document": "+ Document",
        "web.write.prompt-project": "Nom du nouveau projet (lettres, chiffres, - et _, 20 au plus) :",
        "web.write.prompt-document": "Nom du nouveau document (.md est ajouté sans extension) :",
        "web.write.bad-name": "Ce nom n'est pas possible : lettres, chiffres, - et _ seulement, pas trop long",
        "web.write.font": "Police",
        "web.write.font-sans": "Sans empattement",
        "web.write.font-serif": "Avec empattement",
        "web.write.font-mono": "Machine à écrire",
        "web.write.preview": "Aperçu",
        "web.write.edit": "Modifier",
        "web.write.save": "Enregistrer",
        "web.write.saving": "Enregistrement...",
        "web.write.saved": "Enregistré",
        "web.write.unsaved": "Modifications non enregistrées",
        "web.write.failed": "NON ENREGISTRÉ",
        "web.write.loading": "Chargement...",
        "web.write.empty": "Ce projet n'a pas encore de document : + Document en crée un.",
    },
    "cs": {
        "web.title": "Draftling",
        "web.files.rename": "Přejmenovat",
        "web.files.new-folder": "Nová složka",
        "web.files.prompt-rename": "Nový název (písmena, číslice, - a _):",
        "web.files.prompt-folder": "Název nové složky (písmena, číslice, - a _):",
        "web.files.uploading": "Nahrávání {name}: {percent} %",
        "web.files.uploaded": "{name} nahráno",
        "web.files.downloading": "Stahování {name}: {percent} %",
        "web.files.too-long": "Název nebo cesta je příliš dlouhá (nejvýše 64 znaků)",
        "web.tab.write": "Psát",
        "web.write.project": "Projekt",
        "web.write.document": "Dokument",
        "web.write.new-project": "+ Projekt",
        "web.write.new-document": "+ Dokument",
        "web.write.prompt-project": "Název nového projektu (písmena, číslice, - a _, nejvýše 20):",
        "web.write.prompt-document": "Název nového dokumentu (bez přípony se přidá .md):",
        "web.write.bad-name": "Tento název nelze použít: jen písmena, číslice, - a _, ne příliš dlouhý",
        "web.write.font": "Písmo",
        "web.write.font-sans": "Bezpatkové",
        "web.write.font-serif": "Patkové",
        "web.write.font-mono": "Psací stroj",
        "web.write.preview": "Náhled",
        "web.write.edit": "Upravit",
        "web.write.save": "Uložit",
        "web.write.saving": "Ukládání...",
        "web.write.saved": "Uloženo",
        "web.write.unsaved": "Neuložené změny",
        "web.write.failed": "NEULOŽENO",
        "web.write.loading": "Načítání...",
        "web.write.empty": "Projekt zatím nemá dokumenty: + Dokument jeden vytvoří.",
    },
    "sk": {
        "web.title": "Draftling",
        "web.files.rename": "Premenovať",
        "web.files.new-folder": "Nový priečinok",
        "web.files.prompt-rename": "Nový názov (písmená, číslice, - a _):",
        "web.files.prompt-folder": "Názov nového priečinka (písmená, číslice, - a _):",
        "web.files.uploading": "Nahrávanie {name}: {percent} %",
        "web.files.uploaded": "{name} nahrané",
        "web.files.downloading": "Sťahovanie {name}: {percent} %",
        "web.files.too-long": "Názov alebo cesta je príliš dlhá (najviac 64 znakov)",
        "web.tab.write": "Písať",
        "web.write.project": "Projekt",
        "web.write.document": "Dokument",
        "web.write.new-project": "+ Projekt",
        "web.write.new-document": "+ Dokument",
        "web.write.prompt-project": "Názov nového projektu (písmená, číslice, - a _, najviac 20):",
        "web.write.prompt-document": "Názov nového dokumentu (bez prípony sa pridá .md):",
        "web.write.bad-name": "Tento názov nemožno použiť: len písmená, číslice, - a _, nie príliš dlhý",
        "web.write.font": "Písmo",
        "web.write.font-sans": "Bezpätkové",
        "web.write.font-serif": "Pätkové",
        "web.write.font-mono": "Písací stroj",
        "web.write.preview": "Náhľad",
        "web.write.edit": "Upraviť",
        "web.write.save": "Uložiť",
        "web.write.saving": "Ukladanie...",
        "web.write.saved": "Uložené",
        "web.write.unsaved": "Neuložené zmeny",
        "web.write.failed": "NEULOŽENÉ",
        "web.write.loading": "Načítavanie...",
        "web.write.empty": "Projekt zatiaľ nemá dokumenty: + Dokument jeden vytvorí.",
    },
}


def upsert(path, strings, anchor):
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
        a = next(i for i, l in enumerate(lines) if l.startswith(anchor))
        lines.insert(a + 1, entry)
        changed += 1
    with io.open(path, "w", encoding="utf-8", newline="") as f:
        f.write(newline.join(lines))
    return changed


def main():
    for code, strings in DEVICE.items():
        print(code, "device changed", upsert(os.path.join(ROOT, "lang", code + ".toml"), strings, "key.create"))
    for code, strings in WEB.items():
        print(code, "web changed", upsert(os.path.join(ROOT, "lang", "web", code + ".toml"), strings, "web.files.unused-32"))


if __name__ == "__main__":
    main()
