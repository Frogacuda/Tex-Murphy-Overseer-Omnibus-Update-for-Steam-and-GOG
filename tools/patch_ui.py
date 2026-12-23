"""Extract player-facing captions, including labels following layout fields."""
from pathlib import Path
import json
import re

STEAM = Path(__file__).resolve().parents[1] / "steam"
PAGES = {"1024": "Keyboard", "1025": "Preferences", "1047": "Advanced",
         "1026": "Brightness", "1022": "Audio"}


# Early workbooks identified source literals by their previous line number.
LEGACY = {"OV-preferences-" + old: key for old, key in {
    "300-0": "UI-KeepDisplay", "300-1": "UI-Display", "467-1": "OV-1026-9",
    "485-0": "UI-NoMidi", "673-0": "UI-HelpAdvanced", "680-0": "UI-HelpVideo",
    "687-0": "UI-HelpBasic", "695-0": "UI-HelpAudioHQ", "696-0": "UI-HelpAudio",
    "802-0": "UI-Modern", "802-1": "OV-1024-40", "803-0": "UI-Crouch",
    "803-1": "OV-1024-12", "845-0": "UI-HelpControls", "878-0": "UI-Restored",
    "882-0": "UI-Restart"}.items()}
LEGACY["OV-devices-47-0"] = "UI-Recorded"

# Text controls in windows.res omitted by early sheets because their
# captions follow layout tokens. Indices include image and empty controls.
DIALOG_LABELS = {
    "DLG-1032-0": ("Help (F1)", 127, "Hints"),
    "DLG-1032-1": ("Directory", 127, "Hints"),
    "DLG-1032-2": ("OK", 127, "Hints"),
    "DLG-1000-2": ("&Delete Player", 127, "Load game"),
    "DLG-1000-3": ("&Load", 127, "Load game"),
    "DLG-1000-4": ("Cancel", 127, "Load game"),
    "DLG-1000-5": ("Help (F1)", 127, "Load game"),
    "DLG-1000-26": ("Delete &Game", 127, "Load game"),
    "DLG-1001-0": ("&Save", 127, "Save game"),
    "DLG-1001-1": ("Cancel", 127, "Save game"),
    "DLG-1001-2": ("Help (F1)", 127, "Save game"),
    "DLG-1001-39": ("Delete &Game", 127, "Save game"),
    "DLG-1005-0": ("OK", 127, "New player"),
    "DLG-1005-1": ("Entertainment", 127, "New player"),
    "DLG-1005-2": ("Gamer", 127, "New player"),
    "DLG-1005-3": ("Cancel", 127, "New player"),
    "DLG-1005-4": ("Player name:", 127, "New player"),
    "DLG-1005-7": ("Play level:", 127, "New player"),
    "DLG-1004-0": ("Exit", 127, "Dialog 1004"),
    "DLG-1016-0": ("Exit", 127, "Dialog 1016"),
    "DLG-1028-10": ("Clear", 127, "Keypad"),
    "DLG-1030-0": ("Exit", 127, "Dialog 1030"),
}


def catalog():
    rows = {}
    rc = (STEAM / "preferences.rc").read_text()
    for page, block in re.findall(r"(\d+) DIALOG .*?BEGIN(.*?)END", rc, re.S):
        if page not in PAGES:
            continue
        for index, text in enumerate(re.findall(r'CONTROL "([^"]*)"', block)):
            # Count empty controls too. They occupy slots in the dialog template.
            label = re.sub(r"(?<!\S)[xywhdijnosf]:\S+", "", text).strip()
            if label:
                rows[f"OV-{page}-{index}"] = (label, 127, PAGES[page])
    settings = STEAM / "render/settings"
    launcher = STEAM / "render/session/launcher.h"
    pattern = r'(?:translation::ui|Label(?: notice)?)\("((?:UI|OV)-[\w-]+)",\s*((?:"[^"]*"\s*)+),\s*(\d+)\)'
    for path in [*sorted(settings.glob("*.inl")), launcher]:
        for key, literal, limit in re.findall(pattern, path.read_text()):
            label = "".join(re.findall(r'"([^"]*)"', literal))
            if key in rows and rows[key][0] != label:
                raise ValueError(f"Conflicting source for {key}")
            area = {"keyboard-page": "Keyboard", "media-widgets": "Audio",
                    "preference-help": "Preferences help", "launcher": "Startup"}.get(path.stem, "Display")
            rows[key] = (label, int(limit), rows[key][2] if key in rows else area)
    rows.update(DIALOG_LABELS)
    return rows


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--missing-from", type=Path)
    args = parser.parse_args()
    rows = catalog()
    if args.missing_from:
        import openpyxl
        book = openpyxl.load_workbook(args.missing_from, read_only=True)
        for name in ("Omnibus UI", "Patch UI", "Dialogs"):
            if name in book.sheetnames:
                for key, in book[name].iter_rows(min_row=3, max_col=1, values_only=True):
                    rows.pop(LEGACY.get(key, key), None)
        book.close()
    print(json.dumps(rows, indent=2))
