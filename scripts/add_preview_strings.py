#!/usr/bin/env python3
"""One-off (Draftling variant): the words of the file manager's preview in the page's catalogs (lang/web/*.toml),
after `web.files.unused-32`. A key that is there is replaced. Running it again changes nothing."""
import os

from add_web_strings import ROOT, upsert

WEB = {
    "en": {
        "web.files.preview": "Preview",
        "web.preview.close": "Close",
        "web.preview.loading": "Loading {name}: {percent}%",
        "web.preview.viewer": "Loading the PDF viewer...",
        "web.preview.viewer-missing": "The PDF viewer is not in this firmware",
        "web.preview.prev": "Previous",
        "web.preview.next": "Next",
        "web.preview.page": "Page {n} of {total}",
        "web.preview.zoom-in": "Larger",
        "web.preview.zoom-out": "Smaller",
        "web.preview.too-large": "Too large to preview ({size}). Download it instead.",
        "web.preview.no-preview": "No preview for this kind of file. Download it to open it on a computer.",
        "web.preview.pdf-failed": "The PDF could not be opened",
        "web.preview.cut": "Only the first 1 MB is shown.",
        "web.preview.type": "Type",
    },
    "de": {
        "web.files.preview": "Ansehen",
        "web.preview.close": "Schließen",
        "web.preview.loading": "{name} wird geladen: {percent} %",
        "web.preview.viewer": "PDF-Anzeige wird geladen...",
        "web.preview.viewer-missing": "Die PDF-Anzeige ist nicht in dieser Firmware",
        "web.preview.prev": "Zurück",
        "web.preview.next": "Weiter",
        "web.preview.page": "Seite {n} von {total}",
        "web.preview.zoom-in": "Größer",
        "web.preview.zoom-out": "Kleiner",
        "web.preview.too-large": "Zu groß für die Vorschau ({size}). Bitte herunterladen.",
        "web.preview.no-preview": "Keine Vorschau für diese Art Datei. Herunterladen und am Computer öffnen.",
        "web.preview.pdf-failed": "Das PDF ließ sich nicht öffnen",
        "web.preview.cut": "Nur das erste 1 MB wird gezeigt.",
        "web.preview.type": "Typ",
    },
    "fr": {
        "web.files.preview": "Aperçu",
        "web.preview.close": "Fermer",
        "web.preview.loading": "Chargement de {name} : {percent} %",
        "web.preview.viewer": "Chargement du lecteur PDF...",
        "web.preview.viewer-missing": "Le lecteur PDF n'est pas dans ce micrologiciel",
        "web.preview.prev": "Précédente",
        "web.preview.next": "Suivante",
        "web.preview.page": "Page {n} sur {total}",
        "web.preview.zoom-in": "Plus grand",
        "web.preview.zoom-out": "Plus petit",
        "web.preview.too-large": "Trop grand pour l'aperçu ({size}). Téléchargez-le.",
        "web.preview.no-preview": "Pas d'aperçu pour ce type de fichier. Téléchargez-le pour l'ouvrir sur un ordinateur.",
        "web.preview.pdf-failed": "Impossible d'ouvrir le PDF",
        "web.preview.cut": "Seul le premier Mo est affiché.",
        "web.preview.type": "Type",
    },
    "cs": {
        "web.files.preview": "Náhled",
        "web.preview.close": "Zavřít",
        "web.preview.loading": "Načítání {name}: {percent} %",
        "web.preview.viewer": "Načítání prohlížeče PDF...",
        "web.preview.viewer-missing": "Prohlížeč PDF není v tomto firmwaru",
        "web.preview.prev": "Předchozí",
        "web.preview.next": "Další",
        "web.preview.page": "Strana {n} z {total}",
        "web.preview.zoom-in": "Větší",
        "web.preview.zoom-out": "Menší",
        "web.preview.too-large": "Příliš velké pro náhled ({size}). Stáhněte si to.",
        "web.preview.no-preview": "Pro tento druh souboru není náhled. Stáhněte ho a otevřete v počítači.",
        "web.preview.pdf-failed": "PDF nelze otevřít",
        "web.preview.cut": "Zobrazen je jen první 1 MB.",
        "web.preview.type": "Typ",
    },
    "sk": {
        "web.files.preview": "Náhľad",
        "web.preview.close": "Zavrieť",
        "web.preview.loading": "Načítavanie {name}: {percent} %",
        "web.preview.viewer": "Načítavanie prehliadača PDF...",
        "web.preview.viewer-missing": "Prehliadač PDF nie je v tomto firmvéri",
        "web.preview.prev": "Predchádzajúca",
        "web.preview.next": "Ďalšia",
        "web.preview.page": "Strana {n} z {total}",
        "web.preview.zoom-in": "Väčšie",
        "web.preview.zoom-out": "Menšie",
        "web.preview.too-large": "Príliš veľké na náhľad ({size}). Stiahnite si to.",
        "web.preview.no-preview": "Pre tento druh súboru nie je náhľad. Stiahnite ho a otvorte v počítači.",
        "web.preview.pdf-failed": "PDF nemožno otvoriť",
        "web.preview.cut": "Zobrazený je len prvý 1 MB.",
        "web.preview.type": "Typ",
    },
}


def main():
    for code, strings in WEB.items():
        path = os.path.join(ROOT, "lang", "web", code + ".toml")
        print(code, "preview changed", upsert(path, strings, "web.files.unused-32"))


if __name__ == "__main__":
    main()
