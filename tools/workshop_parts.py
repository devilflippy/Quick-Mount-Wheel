#!/usr/bin/env python3
"""Adds the parts of the second page (barrel, stock, handguard...) to Data/QuickMountWheel.txt.

  python3 tools/workshop_parts.py weapon_mods_catalog.inc

The catalogue is src/weapon_mods_catalog.inc of Kerosene (MIT, github.com/ACDevkit/kerosene). Lines already written by this
script are replaced; the six slots of the first page are left as they are. A slot with a single part has nothing to change.
"""
import pathlib
import re
import sys

KINDS = {"Barrel": 6, "Stock": 7, "Grip": 8, "Pistol Grip": 8, "Handguard": 9, "Forend": 10, "Receiver": 11, "Frame": 12,
         "Slide": 13, "Trigger": 14, "Handle": 15, "Furniture": 16, "Engraving": 17}
# Guns with nothing to change on the first page
EXTRA = {0x796A1F2A: "Hawk & Little Morgan", 0x9A605B86: "Hillinger Boomer"}
# The same English word already names something else in the translations: "Light" is the lamp, "Aftermarket" the sights
RENAMED = {"Light": "Lightweight", "Removal": "Removed", "Aftermarket": "Aftermarket part"}
TABLE = pathlib.Path(__file__).resolve().parent.parent / "mods/QuickMountWheel/Data/QuickMountWheel.txt"


def block(text, name):
    start = text.index(name + "[] = {") + len(name) + 6
    return text[start:text.index("};", start) if name == "kWmNeeds" else text.index("\n};", start)]


def rows(text):
    for line in text.splitlines():
        found = re.match(r'\s*\{([^"]*)(?:"((?:[^"\\]|\\.)*)")?\},?\s*$', line)
        if found:
            numbers = [int(x.strip().rstrip("u"), 0) for x in found[1].split(",") if x.strip()]
            yield numbers, (found[2] or "").replace('\\"', '"')


def catalogue(path):
    text = pathlib.Path(path).read_text("utf-8")
    kinds = re.findall(r'"([^"]*)"', block(text, "kWmKinds"))
    parts = list(rows(block(text, "kWmParts")))
    slots = [r for r, _ in rows(block(text, "kWmSlots"))]
    for (gun, _, _, first, count), _ in rows(block(text, "kWmWeapons")):
        for slot, kind, finish, at, many, _ in slots[first:first + count]:
            kind = KINDS.get(kinds[kind].removeprefix("Parts|"))
            named = [(r[0], RENAMED.get(name, name)) for r, name in parts[at:at + many] if name]
            if not finish and kind and len(named) > 1:
                yield gun, kind, slot, named


def main():
    more = {}
    for gun, kind, slot, named in catalogue(sys.argv[1]):
        more.setdefault(gun, []).append((kind, slot, named))
    out, gun, keep, done = [], None, True, set()

    def flush():
        if gun in more and gun not in done:
            done.add(gun)
            for kind, slot, named in sorted(more[gun], key=lambda x: x[0]):
                out.append(f"E {kind} {slot:08X}")
                out.extend(f"P {part:08X} {name}" for part, name in named)

    for line in TABLE.read_text("utf-8").splitlines():
        if line.startswith("ARME "):
            flush()
            gun, keep = int(line.split()[1], 16), True
            if gun in EXTRA:
                gun, keep = None, False
        elif line.startswith("E "):
            keep = int(line.split()[1]) < 6
        if keep:
            out.append(line)
    flush()
    for gun, name in EXTRA.items():
        out.append(f"ARME {gun:08X} {name}")
        flush()
    TABLE.write_text("\n".join(out) + "\n", "utf-8", newline="\n")
    print(f"{len(done)} guns, {sum(len(more[g]) for g in done)} slots; not in the table: {[f'{g:08X}' for g in more if g not in done]}")


main()
