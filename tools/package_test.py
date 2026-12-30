"""Build local 6Mods test archives after build.cmd. Never install anything."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

root = Path(__file__).resolve().parents[1]
mod = "QuickMountWheel"
wheel = mod == "QuickMountWheel"
langs = "de en es es-mx fr it ja ko pl pt-br ru zh-cn zh-tw".split()
assets = [f"{mod}/{mod}.default.ini", *(f"{mod}/Languages/{mod}.{lang}.txt" for lang in langs)]
if wheel:
    assets += [f"{mod}/Data/{mod}.txt", *(f"{mod}/Icons/jeu-{n:02}.png" for n in range(2, 14))]
    images = sorted(p.relative_to(root / "mods").as_posix()
                    for p in (root / "mods/QuickMountWheel/Icons/states").glob("*.png"))
    if len(images) != 42:
        raise ValueError("Expected 42 attachment icons")
    assets += images
base = {a: (root / "mods" / a).read_bytes() for a in assets}
base[mod + ".asi"] = (root / "out" / "mods" / (mod + ".asi")).read_bytes()
for host, folder in [("VISE", "plugins"), ("ViceHook", "mods")]:
    payload = {folder + "/" + key: data for key, data in base.items()}
    if wheel and host == "VISE":
        circle = "plugins/QuickMountWheelCircle.asi"
        payload[circle] = (root / "out" / circle).read_bytes()
    target = root / "out" / f"{root.name}-TEST-Mouse-2-{host}-6Mods.zip"
    with ZipFile(target, "w", ZIP_DEFLATED) as z:
        for key, data in payload.items():
            z.writestr(key, data)
        z.write(root / "LICENSE", "docs/LICENSE")
        for notice in sorted((root / "licenses").glob("*.txt")):
            z.write(notice, "docs/licenses/" + notice.name)
        z.writestr("docs/README.md", f"""# {mod} TEST Mouse 2 — {host}
FR — Dans QuickMountWheel.ini, section [Options.Controls.Mouse], MouseSensitivity = 100 par défaut, comme la roue du jeu.
Une valeur plus petite réduit la course. 0 rétablit la course basée sur la hauteur.
Ne remplace pas tes touches personnalisées. Teste le chargeur puis le viseur et le retour au chargeur.
EN — In QuickMountWheel.ini under [Options.Controls.Mouse], MouseSensitivity defaults to 100, the same as the game's wheel.
Lower values shorten mouse travel. 0 restores height-based travel.
Keep your custom bindings. Test magazine to sight and back again.

FR — Installe une seule variante. Vérifie la destination {folder}/ dans 6Mods.
Le chargeur doit déjà être présent. Conserve une copie de tes réglages.
Le correctif du cercle de Quick Mount Wheel nécessite VISE.
EN — Install only one variant. Check the {folder}/ destination in 6Mods.
The loader must already be present. Back up your settings.
Quick Mount Wheel's circle adjustment requires VISE.
""")
    with ZipFile(target) as z:
        assert z.testzip() is None
        assert {k: z.read(k) for k in z.namelist() if not k.startswith("docs/")} == payload
    print(target.name, len(payload))
