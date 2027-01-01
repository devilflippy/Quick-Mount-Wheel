# Quick Mount Wheel

Change attachments from the weapon wheel, compare stats on a 3D preview and save three presets per weapon. Use the vehicle’s weapon inventory for compatible workshop changes.

[Known issues and planned features](#known-issues-and-planned-features)

**GTA VI · Story Mode · PC · 1.2.0**

**[Download · Quick-Mount-Wheel-1.2.0-6Mods.zip](https://github.com/devilflippy/Quick-Mount-Wheel/releases/download/v1.2.0/Quick-Mount-Wheel-1.2.0-6Mods.zip)** · [SHA-256](https://github.com/devilflippy/Quick-Mount-Wheel/releases/download/v1.2.0/Quick-Mount-Wheel-1.2.0-6Mods.sha256)

**6Mods + VISE** — Choose the matching Quick-Mount-Wheel-1.2.0-6Mods.zip in **My Mods → Install an archive from this PC**. Confirm that all **113 files** target **VISE plugins**. The 13 guides, README and license notices stay in `docs/` inside the ZIP. Use VISE's included ViceHook bridge. Keep one installation only. Back up your INI and presets before removing a previous copy.

[6Mods package guide](docs/edit/6mods/README.md)

**Why keep the .txt files?** The mod loads menu translations from `QuickMountWheel/Languages/QuickMountWheel.<language>.txt`. The wheel also loads its weapon and attachment data from `QuickMountWheel/Data/QuickMountWheel.txt`. Only `plugins/` goes into the game.

### 1.2.0 · Every part at the trunk

- At the trunk, Customize has a second page: barrel, stock, grip, handguard, forend, receiver, frame, slide, trigger, handle, furniture and engraving. 51 weapons have at least one of these parts. Right-click, or press `RB/R1`, to switch page.
- Only the parts you own are offered. Unique weapons stay locked.
- The game accepts any mix of parts, even impossible ones. The wheel does not: it says under the slots which part a choice would remove or add, before you confirm.
- Presets remember these parts, and change them only at the trunk.
- With Under Cover Carry installed, the wheel says which stocks fold or collapse.
- Fixed: on a controller, Customize did not open at the trunk. The game uses `A/Cross`, the mod was waiting for `RT/R2`. Settings files from older versions work without any change.
- New settings: `TrunkParts` turns the second page off, and `SwitchPage` changes its key and button.

### 1.1.0 · Trunk, concealment and in-game settings

- New `TrunkOnly` setting: Customize only opens in the trunk weapon inventory. Off by default.
- With Under Cover Carry 1.2.0 and its size limit, an eye shows whether the gun can be concealed, and which parts prevent it. The reason is written under the wheel.
- At the trunk, Customize opens as soon as the ring is full. You had to hold the button longer before.
- The 3D weapon stays visible next to walls and objects, and it is lit day and night. Numpad + and - change the light in Customize.
- The wheel no longer holds the game at 60 FPS while it is open.
- The parts of unique weapons can no longer be changed.
- Settings are in English, sorted by topic, and have a page in the Kerosene menu.

### In-game settings with Kerosene

With [Kerosene](https://github.com/ACDevkit/Kerosene) loaded from the same folder as the mod, its menu shows a **Quick Mount Wheel** page under **Addons** with the same settings, in the mod's language. Kerosene is optional. Without it, edit the INI file. Both change the same file.

**With 6Mods**, Kerosene goes to `mods/` and this mod to `plugins/`, so Kerosene cannot see it. Also install [Quick-Mount-Wheel-1.2.0-6Mods-Kerosene.zip](https://github.com/devilflippy/Quick-Mount-Wheel/releases/download/v1.2.0/Quick-Mount-Wheel-1.2.0-6Mods-Kerosene.zip), a small link file for Kerosene's folder. You do not need it with the manual ZIP.

### Updating

From 1.1.0, nothing to convert: your file is kept and the new settings use their defaults. Coming from 1.0.3 or older, settings names changed to English: on first launch the mod rewrites your settings file with the new names and keeps your values. Your old file stays beside it as `QuickMountWheel.before-1.2.0.ini`.

### 1.0.3 · Mouse, display and long guns

- The mouse now selects slots with the same feel as the game's own wheel. `MouseSensitivity` in `[Mouse]` adjusts it in percent (default 100).
- With a Windows display scale above 100%, the mouse no longer sticks to the bottom or right slots.
- The slot no longer changes while you scroll through parts.
- The slots, prompts and 3D weapon no longer flicker when customization opens. Use an up-to-date VISE: the fix was confirmed in game with 1.2.2.
- Turning mouse selection off now really works (`MouseSelection = 0`). The optional `PreviousSlot` and `NextSlot` keys under `[Keyboard]` change slot without it.
- The wheel reads the second long gun you carry directly.
- From this version on, the license is GPL-3.0-only.

`MouseRadius` from the 1.0.3 prereleases is no longer used. You can leave the line in your file.

### 1.0.2 · DualSense & installation

This release adds PS5 DualSense support and fixes dropped L1 input when Windows batches USB reports. It also improves game detection with standalone ViceHook and the VISE bridge. The tested binaries retain the build ID `1.0.2-rc4` in diagnostic logs.

Also back up QuickMountWheel.memoire.txt if present. Back up QuickMountWheel.ini before installing. Keep `QuickMountWheel/` next to `QuickMountWheel.asi`. On first launch the mod creates `QuickMountWheel/QuickMountWheel.ini` from a remaining legacy file or the `QuickMountWheel.default.ini` template. Existing personal settings take priority. Translations are in `QuickMountWheel/Languages/`. This version retains direct DualSense support, the USB batch fix and Xbox via ViceHook.

### 1.0.1 · VISE HUD fix

VISE could show the 3D weapon with empty attachment slots. The plugin now identifies itself to VISE so it can draw the wheel overlay. With `StateIcons = 1`, fitted or confirmed parts appear in color, available parts in grayscale and locked slots in solid black. Keep the 84 images in `QuickMountWheel/Icons/states/`.

### Manual installation

[Download · Quick-Mount-Wheel-1.2.0.zip](https://github.com/devilflippy/Quick-Mount-Wheel/releases/download/v1.2.0/Quick-Mount-Wheel-1.2.0.zip) · [SHA-256](https://github.com/devilflippy/Quick-Mount-Wheel/releases/download/v1.2.0/Quick-Mount-Wheel-1.2.0.sha256)

Use the mod ZIP in Releases. GitHub source archives do not include playable modules.

## Known issues and planned features

Please check these lists before opening an [issue](https://github.com/devilflippy/Quick-Mount-Wheel/issues): everything here is already known or planned.

### Known issues

No known issue at the moment.

### Fixed in 1.0.3

- The wheel could display incorrectly the first time it opened in a session.
- The mouse could stick to the bottom or right slots when the Windows display scale was above 100%.

### Planned features

No release date yet.

- Support for reticles from other sight mods.

### Bugs and ideas

**Found a bug or have an idea?** Open an [issue](https://github.com/devilflippy/Quick-Mount-Wheel/issues/new) on GitHub and include:
- your mod version and PC port (for example Vodka or Vodka Continued) with its version
- what you did, what happened and what you expected, with a video or screenshot if you can
- keyboard and mouse, or controller model and USB or Bluetooth
- your other gameplay or control mods
- for display or mouse problems, your resolution and Windows display scale
- `QuickMountWheel.log` and `vise.log` from the same session. Remove any personal paths first.

For an idea, just describe what you would like and why.

## Manuals for the manual ZIP

For 6Mods, use the guides in the 6Mods ZIP. Its settings and translations live in `plugins/`. The rest of this page describes the manual ZIP.

[English](docs/en.pdf) · [Français](docs/fr.pdf) · [Deutsch](docs/de.pdf) · [Italiano](docs/it.pdf) · [Español (España)](docs/es.pdf)

[Español (Latinoamérica)](docs/es-mx.pdf) · [Português (Brasil)](docs/pt-br.pdf) · [Polski](docs/pl.pdf) · [Русский](docs/ru.pdf) · [日本語](docs/ja.pdf)

[한국어](docs/ko.pdf) · [简体中文](docs/zh-cn.pdf) · [繁體中文](docs/zh-tw.pdf)

## Getting started

Back up your save. Use an isolated offline Story Mode profile. Close the game before installing, updating or removing files. Disable any earlier combined test modules in the test profile before using these separate builds. Keep a copy of settings and presets.

The target is GTA VI 1.0.2.1 with VISE and its ViceHook on Windows x64. 1.2.0 was tested in game with VISE 1.2.6. Keep VISE up to date. Other builds can change the inventory or UI layout. The game, launcher, VISE and ViceHook are not bundled.

Copy **mods** and **plugins** from the release beside vodka.exe. Keep QuickMountWheel.asi and the entire QuickMountWheel directory in **mods**. QuickMountWheelCircle.asi belongs in **plugins**.

1. Hold **Tab** and left-click, or hold **LB/L1**, then hold **A/Cross**.
2. Choose a slot with the mouse or right stick. Browse with **Q/E** on QWERTY, **A/E** on AZERTY or left/right on the D-pad.
3. Confirm each part with **Space**, **A** or **Cross**. Release the wheel to fit your choices. Browsing alone changes the preview.
4. Hold **1**, **2**, **3** or **Y/Triangle** for presets. Restore the last part with **F** or D-pad down. Keep the generated QuickMountWheel.memoire.txt when updating.

### Workshop and compatibility

- By default the mod offers compatible purchased parts. A restricted mount can require the gun shop for the first optic. Compatible handguard changes require the actual trunk weapon inventory. Standing beside a vehicle is insufficient.
- At the trunk, a right click or `RB/R1` opens the second page with the other parts you own. Set TrunkParts to 0 to remove it.
- Set TrunkOnly to 1 to customize only from the trunk weapon inventory. In the field, the weapon wheel then stays as the game made it. Off by default.
- Leave UnlockAllParts at 0 unless you intend to change ownership of unpurchased parts in a test save.
- [Under Cover Carry](https://github.com/devilflippy/Under-Cover-Carry) is optional. With both installed, the wheel can show a calculated stat panel for a concealed gun. This mod does not enable concealment by itself.
- The preview is confined to the customization screen. This build does not adjust first-person aiming or weapon poses. Other wheel replacements and input remappers have not been validated with these separate builds.

## Editing and rebuilding

- To package the current build, run `python tools/package_release.py` after **build.cmd**. It needs Python 3.10+, ReportLab and the guide fonts, and writes both ZIPs and their checksums to `out/`.
- [Settings template](mods/QuickMountWheel/QuickMountWheel.default.ini) groups the settings by topic, with an explanation for each. The guides explain them in every language. Changes apply the next time you open Customize.
- In [Languages](mods/QuickMountWheel/Languages), edit the right side of each **English key = translation** line in **QuickMountWheel.xx.txt**. Keep the spaces around the equals sign and save as UTF-8. Missing entries fall back to English. The same lines are used in the mod, in the Kerosene menu and in the guides. Keep each line under 1,190 bytes. Set **Language = auto** or choose a code such as **fr** or **es-mx**.
- The [editable guides](docs/edit) use one line per field. The settings tables come from the Languages files and the settings template. Run **python tools/manuals.py** with Python 3 and ReportLab to regenerate the PDFs. The script uses Windows fonts. Set GUIDE_FONTS to override the font directory.
- Use an **x64 Native Tools Command Prompt for VS 2022** with C++20 and the Windows SDK. Set **VISE_SDK** to the SDK include directory containing **vise.hpp**. Run **test.cmd** for offline tests, then **build.cmd**. The build writes to **out**. Neither command starts the game.
- To uninstall, close the game and remove only the files supplied by this mod. Leave shared folders and dependencies in place.

## Credits and license

Copyright © 2026 DevilFlippy. Licensed under the [GNU General Public License, version 3 only](LICENSE). Versions up to 1.0.2 remain available under [MIT](licenses/devilflippy-mit.txt).

Unofficial project for Story Mode. No affiliation with Rockstar Games or Take-Two.

- [VISE](https://github.com/letilav0/VISE) and [ViceHook](https://github.com/0x000NULL/vicehook) for the plugin and script interfaces. See [notices](licenses).
- [Neon Weapon Wheel](https://github.com/lima-ux/neon-weapon-wheel) by lima-ux for wheel layout research.
