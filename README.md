# Quick Mount Wheel

Change attachments from the weapon wheel, compare stats on a 3D preview and save three presets per weapon. Use the vehicle’s weapon inventory for compatible workshop changes.

Change les accessoires depuis la roue, compare les statistiques avec l’aperçu 3D et conserve trois préréglages par arme. Ouvre l’inventaire d’armes du coffre pour les modifications d’atelier compatibles.

**GTA VI · Story Mode · PC** · [GPL-3.0-only](LICENSE)

### Downloads / Téléchargements · v1.0.2 (MIT)

**[Download / Télécharger · Quick-Mount-Wheel-1.0.2-6Mods.zip](https://github.com/devilflippy/Quick-Mount-Wheel/releases/download/v1.0.2/Quick-Mount-Wheel-1.0.2-6Mods.zip)** · [SHA-256](https://github.com/devilflippy/Quick-Mount-Wheel/releases/download/v1.0.2/Quick-Mount-Wheel-1.0.2-6Mods.sha256)

**6Mods + VISE** — Choose the matching Quick-Mount-Wheel-1.0.2-6Mods.zip in **My Mods → Install an archive from this PC**. Confirm that all **71 files** target **VISE plugins**. The 13 guides, README and license notices stay in `docs/` inside the ZIP. Use VISE's included ViceHook bridge. Keep one installation only. Back up your INI and presets before removing a previous copy.

**6Mods + VISE** — Dans **Mes mods → Installer une archive du PC**, sélectionne Quick-Mount-Wheel-1.0.2-6Mods.zip. Vérifie que les **71 fichiers** vont dans **Plugins VISE**. Les 13 guides, le README et les licences restent dans `docs/` dans le ZIP. Utilise le pont ViceHook fourni par VISE. Garde une seule installation. Sauvegarde tes réglages et tes préréglages avant de retirer une ancienne copie.

[6Mods package guide / Guide du paquet 6Mods](docs/edit/6mods/README.md)

**Why keep the .txt files?** The mod loads menu translations from `QuickMountWheel/Languages/QuickMountWheel.<language>.txt`. The wheel also loads its weapon and attachment data from `QuickMountWheel/Data/QuickMountWheel.txt`. Only `plugins/` goes into the game.

**Pourquoi garder les .txt ?** Le mod lit les traductions des menus dans `QuickMountWheel/Languages/QuickMountWheel.<langue>.txt`. La roue lit aussi les données des armes et des accessoires dans `QuickMountWheel/Data/QuickMountWheel.txt`. Seul le contenu de `plugins/` doit être installé.

### 1.0.3-rc4 · Mouse selection / Sélection à la souris (prerelease / préversion)

**EN** · Going back to the previous slot now takes about 55 px of mouse travel at any resolution, instead of 13.5% of the screen height. The slot no longer changes while you scroll through parts. `MouseRadius` in `[Options.Controls.Mouse]` sets the travel (default 40, 0 for the old behavior). `Souris = 0` now really turns mouse selection off, and the optional `Precedent` and `Suivant` keys change slot without it. Controller buttons stay on screen after you release the stick, which has not been tested in game yet. With a Windows display scale above 100%, the mouse no longer jumps to the bottom or right slots (new in rc2). The icons of the Customize page now load as soon as the wheel opens, so slots no longer appear empty the first time (new in rc3). The overlay no longer drops out for moments when the page opens (new in rc4). This prerelease has not been tested with JF PC Native Controls.

**FR** · Revenir à la case précédente demande maintenant environ 55 px de souris à toute résolution, au lieu de 13,5 % de la hauteur de l’écran. La case ne change plus pendant le défilement des pièces. `MouseRadius` dans `[Options.Controls.Mouse]` règle la course (40 par défaut, 0 pour l’ancien comportement). `Souris = 0` coupe enfin la sélection à la souris, et les touches facultatives `Precedent` et `Suivant` changent de case sans elle. Les boutons de la manette restent affichés quand tu relâches le stick, ce qui n’a pas encore été testé en jeu. Avec une mise à l’échelle de Windows supérieure à 100 %, la souris ne saute plus vers les cases du bas ou de droite (nouveau dans la rc2). Les icônes de la page Personnaliser sont chargées dès l’ouverture de la roue, donc plus de cases vides à la première ouverture (nouveau dans la rc3). L’affichage ne disparaît plus par moments à l’ouverture de la page (nouveau dans la rc4). Cette préversion n’a pas été testée avec JF PC Native Controls.

### 1.0.2 · DualSense & installation

**EN** · This release adds PS5 DualSense support and fixes dropped L1 input when Windows batches USB reports. It also improves game detection with standalone ViceHook and the VISE bridge. The tested binaries retain the build ID `1.0.2-rc4` in diagnostic logs.

**FR** · Cette version ajoute la prise en charge de la DualSense PS5 et corrige les interruptions de L1 quand Windows regroupe plusieurs rapports USB. La détection du jeu a aussi été améliorée avec ViceHook autonome et le pont VISE. Les modules validés conservent l’identifiant `1.0.2-rc4` dans les journaux.

**FR** · Sauvegarde aussi QuickMountWheel.memoire.txt s’il existe. Sauvegarde ton QuickMountWheel.ini avant l’installation. Garde le dossier `QuickMountWheel/` à côté de `QuickMountWheel.asi`. Le premier lancement crée `QuickMountWheel/QuickMountWheel.ini` depuis ton ancien fichier s’il est encore présent ou depuis le modèle `QuickMountWheel.default.ini`. Les réglages personnels existants sont conservés. Les traductions sont dans `QuickMountWheel/Languages/`. Cette version garde la lecture directe de la DualSense, le correctif des doubles rapports USB et le support Xbox via ViceHook.

**EN** · Also back up QuickMountWheel.memoire.txt if present. Back up QuickMountWheel.ini before installing. Keep `QuickMountWheel/` next to `QuickMountWheel.asi`. On first launch the mod creates `QuickMountWheel/QuickMountWheel.ini` from a remaining legacy file or the `QuickMountWheel.default.ini` template. Existing personal settings take priority. Translations are in `QuickMountWheel/Languages/`. This version retains direct DualSense support, the USB batch fix and Xbox via ViceHook.

### 1.0.1 · VISE HUD fix / Correctif d’affichage VISE

VISE could show the 3D weapon with empty attachment slots. The plugin now identifies itself to VISE so it can draw the wheel overlay. With `StateIcons = 1`, fitted or confirmed parts appear in color, available parts in grayscale and locked slots in solid black. Keep the 42 images in `QuickMountWheel/Icons/states/`.

La roue pouvait afficher l’arme en 3D avec des cases vides. VISE reconnaît désormais le module et peut afficher les accessoires et les commandes. Avec `StateIcons = 1`, les pièces montées ou validées sont en couleur, les pièces disponibles en noir et blanc et les cases verrouillées en noir. Conserve les 42 images dans `QuickMountWheel/Icons/states/`.

### Manual installation / Installation manuelle

[Download / Télécharger · Quick-Mount-Wheel-1.0.2.zip](https://github.com/devilflippy/Quick-Mount-Wheel/releases/download/v1.0.2/Quick-Mount-Wheel-1.0.2.zip) · [SHA-256](https://github.com/devilflippy/Quick-Mount-Wheel/releases/download/v1.0.2/SHA256SUMS.txt)

Use the mod ZIP in Releases. GitHub source archives do not include playable modules.

Télécharge le ZIP du mod dans Releases. Les archives de code source ne contiennent aucun module compilé.

## Manuals for the manual ZIP / Guides de la version manuelle

For 6Mods, use the guides in the 6Mods ZIP. Its settings and translations live in `plugins/`. The rest of this page describes the manual ZIP.

Pour 6Mods, utilise les guides de son ZIP. Les réglages et traductions se trouvent dans `plugins/`. La suite de cette page concerne le ZIP manuel.

[English](docs/en.pdf) · [Français](docs/fr.pdf) · [Deutsch](docs/de.pdf) · [Italiano](docs/it.pdf) · [Español (España)](docs/es.pdf)

[Español (Latinoamérica)](docs/es-mx.pdf) · [Português (Brasil)](docs/pt-br.pdf) · [Polski](docs/pl.pdf) · [Русский](docs/ru.pdf) · [日本語](docs/ja.pdf)

[한국어](docs/ko.pdf) · [简体中文](docs/zh-cn.pdf) · [繁體中文](docs/zh-tw.pdf)

## Getting started

Back up your save. Use an isolated offline Story Mode profile. Close the game before installing, updating or removing files. Disable any earlier combined test modules in the test profile before using these separate builds. Keep a copy of settings and presets.

The target is GTA VI 1.0.2.1 with VISE 0.7.1 and its ViceHook on Windows x64. These are development reference versions. Other builds can change the inventory or UI layout. The game, launcher, VISE and ViceHook are not bundled.

Copy **mods** and **plugins** from the release beside vodka.exe. Keep QuickMountWheel.asi and the entire QuickMountWheel directory in **mods**. QuickMountWheelCircle.asi belongs in **plugins**.

1. Hold **Tab** and left-click, or hold **LB/L1** and press **RT/R2**.
2. Choose a slot with the mouse or right stick. Browse with **Q/E** on QWERTY, **A/E** on AZERTY or left/right on the D-pad.
3. Confirm each part with **Space**, **A** or **Cross**. Release the wheel to fit your choices. Browsing alone changes the preview.
4. Hold **1**, **2**, **3** or **Y/Triangle** for presets. Restore the last part with **F** or D-pad down. Keep the generated QuickMountWheel.memoire.txt when updating.

### Workshop and compatibility

- By default the mod offers compatible purchased parts. A restricted mount can require the gun shop for the first optic. Compatible handguard changes require the actual trunk weapon inventory. Standing beside a vehicle is insufficient.
- Leave ToutesLesPieces at 0 unless you intend to change ownership of unpurchased parts in a test save.
- [Under Cover Carry](https://github.com/devilflippy/Under-Cover-Carry) is optional. With both installed, the wheel can show a calculated stat panel for a concealed gun. This mod does not enable concealment by itself.
- The preview is confined to the customization screen. This build does not adjust first-person aiming or weapon poses. Other wheel replacements and input remappers have not been validated with these separate builds.

## Editing and rebuilding

- To reproduce the historical MIT-licensed v1.0.2 6Mods ZIP with the same binaries, run `python tools/package_6mods.py path/to/Quick-Mount-Wheel-1.0.2.zip` using the verified manual release ZIP, Python 3.10+, ReportLab and the guide fonts. The script checks the original SHA-256 and writes the ZIP and its checksum to `out/`. Edit the translated installation paragraphs in [install.txt](docs/edit/6mods/install.txt).
- To package the current build, run `python tools/package_release.py` after **build.cmd**, with the same Python requirements. It writes both ZIPs and their checksums to `out/`.
- [Settings template](mods/QuickMountWheel/QuickMountWheel.default.ini) groups options by feature and includes English explanations. The second page of each guide explains the switches in that language. Keep the original key names. Restart after edits.
- In [Languages](mods/QuickMountWheel/Languages), edit the right side of each **English key = translation** line in **QuickMountWheel.xx.txt**. Keep the spaces around the equals sign and save as UTF-8. Missing entries fall back to English. Keep each line under 398 bytes. Set **Langue = auto** or choose a code such as **fr** or **es-mx**.
- The [editable guides](docs/edit) use one line per field. Rows below the text use **key|default|description**. Run **python tools/manuals.py** with Python 3 and ReportLab to regenerate the PDFs. The script uses Windows fonts. Set GUIDE_FONTS to override the font directory.
- Use an **x64 Native Tools Command Prompt for VS 2022** with C++20 and the Windows SDK. Set **VISE_SDK** to the SDK include directory containing **vise.hpp**. Run **test.cmd** for offline tests, then **build.cmd**. The build writes to **out**. Neither command starts the game.
- To uninstall, close the game and remove only the files supplied by this mod. Leave shared folders and dependencies in place.

## License / Licence

Copyright © 2026 DevilFlippy

**English** · This project is licensed under the [GNU General Public License, version 3 only](LICENSE) (`GPL-3.0-only`). You may redistribute and modify it under those terms. It comes without warranty, including any implied warranty of merchantability or fitness for a particular purpose.

**Français** · Ce projet est distribué sous la [licence publique générale GNU, version 3 uniquement](LICENSE) (`GPL-3.0-only`). Tu peux le modifier et le redistribuer selon ces conditions. Il est fourni sans garantie, y compris de qualité marchande ou d’adéquation à un usage particulier.

- **Through v1.0.2 / Jusqu’à la v1.0.2 incluse** · Previously released versions remain available under [MIT](licenses/devilflippy-mit.txt). Les versions déjà publiées restent disponibles sous MIT.
- **Third parties / Composants tiers** · Original MIT notices remain in effect. Les mentions MIT d’origine restent applicables aux composants concernés. [VISE](licenses/vise.txt) · [ViceHook](licenses/vicehook.txt) · [Kerosene](licenses/kerosene.txt) · [Neon Weapon Wheel](licenses/neon-weapon-wheel.txt).

## Credits

Unofficial project for Story Mode. No affiliation with Rockstar Games or Take-Two.

- [VISE](https://github.com/letilav0/VISE) and [ViceHook](https://github.com/0x000NULL/vicehook) for the plugin and script interfaces. See [notices](licenses).
- [Neon Weapon Wheel](https://github.com/lima-ux/neon-weapon-wheel) by lima-ux for wheel layout research.
