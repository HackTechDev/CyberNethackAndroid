#!/usr/bin/env python3
"""Writes the catalog of the map editor (app/assets/mapeditor/catalog.tsv).

Run it again when win/share/*.txt, include/monsters.h or include/objects.h
change, and commit the result (it needs the host gcc):
    python3 sys/android/tools/make_map_catalog.py

Each line is: kind, tile number, name, and for objects the symbol of their
class, then the name to show if it is another one. Kinds are t (terrain, traps...), m (monster) and o (object). Names are
those of the tile files for terrain, and those that level files (des.monster,
des.object) understand for the rest.
"""

import pathlib
import re
import subprocess

ROOT = pathlib.Path(__file__).resolve().parents[3]

# First object of each class, in the order of include/objects.h
CLASSES = {
    "arrow": ")",
    "elven leather helm": "[",
    "adornment": "=",
    "amulet of ESP": '"',
    "large box": "(",
    "tripe ration": "%",
    "gain ability": "!",
    "enchant armor": "?",
    "dig": "+",
    "light": "/",
    "gold piece": "$",
    "dilithium crystal": "*",
    "boulder": "`",
    "heavy iron ball": "0",
    "iron chain": "_",
    "splash of blinding venom": ".",
}
# Tiles without an object: spare labels of scrolls and wands; mail is optional
NO_OBJECT_AFTER = {"?": "stinking cloud", "/": "lightning"}
KEEP = {"blank paper"}
# The engine renames this one at startup: the player chooses the fruit's name
RENAMED = {"slime mold": "fruit"}
NOT_PLACED = {"invisible monster", "long worm tail", "mail daemon", "mail"}


def tiles(name):
    text = (ROOT / "win/share" / name).read_text(encoding="latin-1")
    return re.findall(r"^# tile \d+ \((.*)\)$", text, re.M)


def compiled(source):
    """What the compiler sees: some monsters and objects are disabled."""
    return subprocess.run(
        ["gcc", "-E", "-P", "-w", "-Iinclude", "-DUNIX", "-DANDROID", source],
        cwd=ROOT, check=True, capture_output=True, text=True).stdout


def main():
    lines = []
    monsters = tiles("monsters.txt")
    objects = tiles("objects.txt")
    known_monsters = compiled("src/monst.c")
    known_objects = compiled("src/objects.c")
    males = [m.rpartition(",")[0] for m in monsters if m.endswith(",male")]
    for tile, name in enumerate(monsters):
        name, _, gender = name.rpartition(",")
        if gender.strip() != "male" or name in NOT_PLACED \
                or f'"{name}"' not in known_monsters:
            continue
        if males.count(name) == 1:
            lines.append(("m", tile, name))
        else:
            # Lycanthropes: first their animal form, then the human one
            first = monsters.index(name + ",male") == tile
            form = name.removeprefix("were") if first else "human"
            lines.append(("m", tile, f"{form} {name}", "", name))

    symbol = None
    expected = list(CLASSES)
    spare = False
    for number, label in enumerate(objects):
        name = label.split(" / ")[-1]
        if expected and name == expected[0]:
            # "light" is also a spellbook, but later than "dig"
            if name != "light" or symbol == "+" and label == "glass / light":
                symbol = CLASSES[expected.pop(0)]
                spare = False
        if symbol is None or symbol == "." or name in NOT_PLACED:
            continue
        if f'"{name}"' in known_objects and (not spare or name in KEEP):
            line = ("o", len(monsters) + number, RENAMED.get(name, name), symbol)
            lines.append(line + (name,) if name in RENAMED else line)
        if NO_OBJECT_AFTER.get(symbol) == name:
            spare = True
    assert not expected, expected

    first = len(monsters) + len(objects)
    for number, name in enumerate(tiles("other.txt")):
        if not re.search(r"zap|swallow|explosion|warning|shield|walls", name) \
                or name.startswith("main walls"):
            lines.append(("t", first + number, name))

    out = ROOT / "sys/android/app/assets/mapeditor/catalog.tsv"
    out.parent.mkdir(parents=True, exist_ok=True)
    with out.open("w", encoding="utf-8") as f:
        for line in lines:
            f.write("\t".join(map(str, line)) + "\n")
    print(len(lines), "lines in", out.relative_to(ROOT))


if __name__ == "__main__":
    main()
