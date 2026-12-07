#!/usr/bin/env python3
"""One-off (Draftling variant): the words of the voice memos in every catalog of lang/. A key that is there is
replaced, a missing one is added after `key.create`. Running it again changes nothing."""
import io
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

STRINGS = {
    "en": {
        "home.memo": "Memo",
        "memo.title": "Voice memos",
        "memo.new": "+ New memo",
        "memo.recording": "Recording",
        "memo.playing": "Playing",
        "memo.hint-recording": "Speak near the device; the bar shows what the microphone hears. Enter stops and saves.",
        "memo.hint-playing": "Enter stops.",
        "memo.no-audio": "The microphone or speaker does not answer.",
        "memo.card-full": "The card is full",
        "memo.cut-short": "The card failed: the memo was cut short",
        "memo.saved": "Memo saved",
        "key.stop": "Stop",
        "key.record": "Record",
        "key.play": "Play",
    },
    "de": {
        "home.memo": "Memo",
        "memo.title": "Sprachmemos",
        "memo.new": "+ Neues Memo",
        "memo.recording": "Aufnahme",
        "memo.playing": "Wiedergabe",
        "memo.hint-recording": "Nah am Gerät sprechen; der Balken zeigt, was das Mikrofon hört. Enter beendet und sichert.",
        "memo.hint-playing": "Enter beendet.",
        "memo.no-audio": "Mikrofon oder Lautsprecher antworten nicht.",
        "memo.card-full": "Die Karte ist voll",
        "memo.cut-short": "Kartenfehler: das Memo ist gekürzt",
        "memo.saved": "Memo gesichert",
        "key.stop": "Stopp",
        "key.record": "Aufn.",
        "key.play": "Hören",
    },
    "fr": {
        "home.memo": "Mémo",
        "memo.title": "Mémos vocaux",
        "memo.new": "+ Nouveau mémo",
        "memo.recording": "Enregistrement",
        "memo.playing": "Lecture",
        "memo.hint-recording": "Parlez près de l'appareil ; la barre montre ce que le micro entend. Entrée arrête et enregistre.",
        "memo.hint-playing": "Entrée arrête.",
        "memo.no-audio": "Le micro ou le haut-parleur ne répond pas.",
        "memo.card-full": "La carte est pleine",
        "memo.cut-short": "Erreur de carte : le mémo est coupé",
        "memo.saved": "Mémo enregistré",
        "key.stop": "Arrêt",
        "key.record": "Enreg.",
        "key.play": "Lire",
    },
    "cs": {
        "home.memo": "Hlas",
        "memo.title": "Hlasové poznámky",
        "memo.new": "+ Nová poznámka",
        "memo.recording": "Nahrávání",
        "memo.playing": "Přehrávání",
        "memo.hint-recording": "Mluvte blízko zařízení; pruh ukazuje, co mikrofon slyší. Enter ukončí a uloží.",
        "memo.hint-playing": "Enter ukončí.",
        "memo.no-audio": "Mikrofon nebo reproduktor neodpovídá.",
        "memo.card-full": "Karta je plná",
        "memo.cut-short": "Chyba karty: poznámka je zkrácena",
        "memo.saved": "Poznámka uložena",
        "key.stop": "Stop",
        "key.record": "Nahrát",
        "key.play": "Přehrát",
    },
    "sk": {
        "home.memo": "Hlas",
        "memo.title": "Hlasové poznámky",
        "memo.new": "+ Nová poznámka",
        "memo.recording": "Nahrávanie",
        "memo.playing": "Prehrávanie",
        "memo.hint-recording": "Hovorte blízko zariadenia; pruh ukazuje, čo mikrofón počuje. Enter ukončí a uloží.",
        "memo.hint-playing": "Enter ukončí.",
        "memo.no-audio": "Mikrofón alebo reproduktor neodpovedá.",
        "memo.card-full": "Karta je plná",
        "memo.cut-short": "Chyba karty: poznámka je skrátená",
        "memo.saved": "Poznámka uložená",
        "key.stop": "Stop",
        "key.record": "Nahrať",
        "key.play": "Prehrať",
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
