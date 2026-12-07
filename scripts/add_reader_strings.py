#!/usr/bin/env python3
"""One-off (Draftling variant): the reader's words in every device catalog (lang/*.toml), after `key.create`.
A key that is there is replaced. Running it again changes nothing."""
import io
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

STRINGS = {
    "en": {
        "home.books": "Books",
        "reader.title": "Books",
        "reader.empty-library": "No books yet. Put .epub or .txt files in the folder books on the card; the Wi-Fi file manager uploads them. A PDF can be converted to EPUB with Calibre.",
        "reader.position": "{chapter}/{chapters} · {page}/{pages}",
        "reader.contents": "Contents",
        "reader.chapter-n": "Chapter {n}",
        "reader.failed": "The book could not be read",
        "reader.too-large": "This text file is too large (4 MB at most)",
        "reader.empty": "The book has no chapters",
        "reader.no-epub": "EPUB books cannot be read on this device",
        "reader.end": "The end",
        "key.contents": "Contents",
    },
    "de": {
        "home.books": "Bücher",
        "reader.title": "Bücher",
        "reader.empty-library": "Noch keine Bücher. .epub- oder .txt-Dateien in den Ordner books auf der Karte legen; die WLAN-Dateiverwaltung lädt sie hoch. Ein PDF lässt sich mit Calibre in EPUB umwandeln.",
        "reader.position": "{chapter}/{chapters} · {page}/{pages}",
        "reader.contents": "Inhalt",
        "reader.chapter-n": "Kapitel {n}",
        "reader.failed": "Das Buch ließ sich nicht lesen",
        "reader.too-large": "Die Textdatei ist zu groß (höchstens 4 MB)",
        "reader.empty": "Das Buch hat keine Kapitel",
        "reader.no-epub": "EPUB-Bücher kann dieses Gerät nicht lesen",
        "reader.end": "Ende",
        "key.contents": "Inhalt",
    },
    "fr": {
        "home.books": "Livres",
        "reader.title": "Livres",
        "reader.empty-library": "Pas encore de livres. Mettez des fichiers .epub ou .txt dans le dossier books de la carte ; le gestionnaire de fichiers Wi-Fi les envoie. Un PDF se convertit en EPUB avec Calibre.",
        "reader.position": "{chapter}/{chapters} · {page}/{pages}",
        "reader.contents": "Sommaire",
        "reader.chapter-n": "Chapitre {n}",
        "reader.failed": "Impossible de lire le livre",
        "reader.too-large": "Ce fichier texte est trop grand (4 Mo au plus)",
        "reader.empty": "Le livre n'a pas de chapitre",
        "reader.no-epub": "Cet appareil ne lit pas les livres EPUB",
        "reader.end": "Fin",
        "key.contents": "Sommaire",
    },
    "cs": {
        "home.books": "Knihy",
        "reader.title": "Knihy",
        "reader.empty-library": "Zatím žádné knihy. Vložte soubory .epub nebo .txt do složky books na kartě; nahraje je správce souborů přes Wi-Fi. PDF lze převést na EPUB v Calibre.",
        "reader.position": "{chapter}/{chapters} · {page}/{pages}",
        "reader.contents": "Obsah",
        "reader.chapter-n": "Kapitola {n}",
        "reader.failed": "Knihu nelze přečíst",
        "reader.too-large": "Textový soubor je příliš velký (nejvýše 4 MB)",
        "reader.empty": "Kniha nemá kapitoly",
        "reader.no-epub": "Toto zařízení neumí číst knihy EPUB",
        "reader.end": "Konec",
        "key.contents": "Obsah",
    },
    "sk": {
        "home.books": "Knihy",
        "reader.title": "Knihy",
        "reader.empty-library": "Zatiaľ žiadne knihy. Vložte súbory .epub alebo .txt do priečinka books na karte; nahrá ich správca súborov cez Wi-Fi. PDF možno previesť na EPUB v Calibre.",
        "reader.position": "{chapter}/{chapters} · {page}/{pages}",
        "reader.contents": "Obsah",
        "reader.chapter-n": "Kapitola {n}",
        "reader.failed": "Knihu nemožno prečítať",
        "reader.too-large": "Textový súbor je príliš veľký (najviac 4 MB)",
        "reader.empty": "Kniha nemá kapitoly",
        "reader.no-epub": "Toto zariadenie nevie čítať knihy EPUB",
        "reader.end": "Koniec",
        "key.contents": "Obsah",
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
        print(code, "reader changed", changed)


if __name__ == "__main__":
    main()
