"""Build the 6Mods and manual release ZIPs from out/ after build.cmd. Never install or upload anything."""
from hashlib import sha256
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

import manuals

VERSION = "1.2.0"
NAME = "Quick-Mount-Wheel-" + VERSION
ROOT = Path(__file__).resolve().parents[1]
EDIT = ROOT / "docs" / "edit"
MODULES = {"QuickMountWheel.asi": "mods", "QuickMountWheelCircle.asi": "plugins"}

MANUAL_README = f"""# Quick Mount Wheel {VERSION}

Garde une copie de tes réglages, de tes préréglages et de ta version actuelle.
Keep a copy of your settings, presets and current version.

## Installation manuelle

Jeu fermé, sauvegarde QuickMountWheel.ini et, s’il existe, QuickMountWheel.memoire.txt en dehors du dossier de jeu. Avec ViceHook, copie le contenu de mods/ et plugins/ dans les dossiers correspondants à côté de vodka.exe, en gardant les sous-dossiers. QuickMountWheelCircle.asi va dans plugins/ et nécessite VISE. Pour 6Mods, utilise uniquement le ZIP séparé qui finit par -6Mods.zip.

Au premier lancement, le mod crée mods/QuickMountWheel/QuickMountWheel.ini depuis l’ancien fichier encore présent ou depuis le modèle QuickMountWheel.default.ini. Un fichier personnel déjà présent dans le nouveau dossier est prioritaire. Ne supprime jamais les dossiers partagés.

Les noms des réglages sont maintenant en anglais. Un fichier d’une ancienne version est converti au premier lancement, et l’ancien reste à côté sous le nom QuickMountWheel.before-1.2.0.ini. Avec Kerosene, les réglages sont aussi dans son menu Addons. Consulte docs/fr.pdf pour les commandes et les autres réglages.

## Manual installation

With the game closed, back up QuickMountWheel.ini and any QuickMountWheel.memoire.txt outside the game directory. With ViceHook, copy the contents of mods/ and plugins/ into the matching folders next to vodka.exe and keep all subfolders. QuickMountWheelCircle.asi belongs in plugins/ and requires VISE. For 6Mods, use only the separate -6Mods.zip.

On first launch the mod creates mods/QuickMountWheel/QuickMountWheel.ini from a remaining legacy file or the QuickMountWheel.default.ini template. An existing personal file in the new location always takes priority. Never remove shared folders.

Settings names are now in English. A file from an older version is converted on first launch, and the old one stays beside it as QuickMountWheel.before-1.2.0.ini. With Kerosene, the settings are also in its Addons menu. See docs/en.pdf for controls and other settings.
"""

def link_readme():
    return """# Quick Mount Wheel: link for Kerosene, 6Mods only

FR : ce fichier va dans mods, à côté de Kerosene.asi. Il affiche les réglages de Quick Mount Wheel dans le menu Addons de Kerosene. Installe aussi Quick Mount Wheel avec son ZIP 6Mods. Inutile avec le ZIP manuel.

EN: this file goes to mods, next to Kerosene.asi. It shows the settings of Quick Mount Wheel in the Addons menu of Kerosene. Also install Quick Mount Wheel with its 6Mods ZIP. Not needed with the manual ZIP.
"""


def guides(installation):
    with TemporaryDirectory() as work:
        for path in sorted(EDIT.glob("*.txt")):
            manuals.build(path, Path(work), installation.get(path.stem))
        return {f"docs/{p.name}": p.read_bytes() for p in Path(work).glob("*.pdf")}


def write(target, entries):
    with ZipFile(target, "w") as archive:
        for name, data in sorted(entries.items()):
            archive.writestr(ZipInfo(name), data, compress_type=ZIP_DEFLATED, compresslevel=9)
    with ZipFile(target) as archive:
        if archive.testzip() or {n: archive.read(n) for n in archive.namelist()} != entries:
            raise ValueError("Archive check failed: " + target.name)
    digest = sha256(target.read_bytes()).hexdigest()
    target.with_suffix(".sha256").write_text(f"{digest}  {target.name}\n", encoding="ascii", newline="\n")
    print(target.name, len(entries), "files", target.stat().st_size, "bytes", digest)


def build(output):
    modules = {n: (ROOT / "out" / folder / n).read_bytes() for n, folder in MODULES.items()}
    if VERSION.encode() not in modules["QuickMountWheel.asi"]:
        raise ValueError("Run build.cmd first: the module does not report " + VERSION)
    assets = {p.relative_to(ROOT / "mods").as_posix(): p.read_bytes()
              for p in (ROOT / "mods" / "QuickMountWheel").rglob("*") if p.is_file()}
    if len(assets) != 111:
        raise ValueError(f"Expected 111 data files, found {len(assets)}")
    legal = {"LICENSE": (ROOT / "LICENSE").read_bytes()}
    legal.update({"licenses/" + p.name: p.read_bytes() for p in (ROOT / "licenses").glob("*.txt")})
    manuals.VERSION = VERSION
    manuals.font("Regular", "arial.ttf")
    manuals.font("Bold", "arialbd.ttf")
    steps = dict(row.split("|", 1) for row in (EDIT / "6mods" / "install.txt").read_text("utf-8").splitlines())
    readme = (EDIT / "6mods" / "README.md").read_text("utf-8")
    if VERSION not in readme:
        raise ValueError("docs/edit/6mods/README.md does not mention " + VERSION)
    output.mkdir(parents=True, exist_ok=True)
    write(output / (NAME + "-6Mods.zip"), {
        **{"plugins/" + n: data for n, data in {**assets, **modules}.items()},
        **{"docs/" + n: data for n, data in legal.items()},
        **guides(steps), "docs/README.md": readme.encode("utf-8")})
    write(output / (NAME + ".zip"), {
        **{"mods/" + n: data for n, data in assets.items()},
        **{f"{folder}/{n}": modules[n] for n, folder in MODULES.items()},
        **legal, **guides({}), "README.md": MANUAL_README.encode("utf-8")})
    link = "QuickMountWheelKerosene.asi"
    write(output / (NAME + "-6Mods-Kerosene.zip"), {
        "mods/" + link: (ROOT / "out" / "6mods" / link).read_bytes(),
        "docs/LICENSE": legal["LICENSE"], "docs/licenses/kerosene.txt": legal["licenses/kerosene.txt"],
        "docs/README.md": link_readme().encode("utf-8")})


if __name__ == "__main__":
    build(Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "out")
