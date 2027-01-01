# Quick Mount Wheel 1.2.0 · 6Mods

## Français

Jeu fermé, sauvegarde QuickMountWheel.ini et, s’il existe, QuickMountWheel.memoire.txt hors du dossier de jeu avant la mise à jour. Pour les anciennes versions, cherche-le à côté du .asi. Conserve aussi tes traductions personnalisées.

1. Vérifie que le profil 6Mods pointe vers le bon dossier VISE. Utilise son pont ViceHook.
2. Si 6Mods propose une mise à jour de la même fiche, utilise cette option. Pour un ZIP local, importe Quick-Mount-Wheel-1.2.0-6Mods.zip depuis Mes mods. Si 6Mods le traite comme un autre mod en conflit, retire seulement l’ancienne entrée après sauvegarde. Garde une seule copie active.
3. Vérifie que les 113 fichiers ciblent les plugins VISE, avec leurs sous-dossiers. QuickMountWheel.asi et QuickMountWheelCircle.asi restent dans plugins. Conserve les sous-dossiers Data, Icons et Languages de QuickMountWheel. Ne remplace aucun chargeur.

Au premier lancement, le mod crée `plugins/QuickMountWheel/QuickMountWheel.ini` depuis l’ancien fichier s’il existe encore ou depuis `QuickMountWheel.default.ini`. Un fichier personnel déjà présent dans le nouveau dossier est prioritaire. S’il vient d’une ancienne version, ses réglages passent aux nouveaux noms anglais et l’ancien fichier reste à côté, sous le nom `QuickMountWheel.before-1.2.0.ini`. Modifie le fichier personnel, le modèle est remplacé lors des mises à jour. Si nécessaire, restaure tes fichiers personnels dans `plugins/QuickMountWheel/` avec le jeu fermé. Le mod ne supprime aucun ancien fichier.

Avec Kerosene, installe aussi Quick-Mount-Wheel-1.2.0-6Mods-Kerosene.zip. Ce petit fichier va dans `mods`, à côté de Kerosene.asi, et affiche les réglages du mod dans le menu Addons de Kerosene.

Pour les commandes, consulte docs/fr.pdf dans le ZIP.

## English

Close the game and back up QuickMountWheel.ini and any QuickMountWheel.memoire.txt outside the game folder before updating. In older versions it sits next to the .asi. Keep your custom translations too.

1. Check that the selected 6Mods profile targets the right VISE folder. Use the included VISE ViceHook bridge.
2. If 6Mods offers an update for the same listing, use it. For a local ZIP, import Quick-Mount-Wheel-1.2.0-6Mods.zip under My Mods. If 6Mods treats it as a different, conflicting mod, back up your files before removing only the old entry. Keep one active copy.
3. Verify that all 113 files target VISE plugins with subfolders intact. Keep QuickMountWheel.asi and QuickMountWheelCircle.asi in plugins. Keep the Data, Icons and Languages folders under QuickMountWheel. Do not replace the loader.

On first launch the mod creates `plugins/QuickMountWheel/QuickMountWheel.ini` from a remaining legacy INI or from `QuickMountWheel.default.ini`. An existing personal INI in the new location always wins. If it comes from an older version, its settings move to the new English names and the old file stays beside it as `QuickMountWheel.before-1.2.0.ini`. Edit the personal file. Updates replace the template. If needed, restore your personal files to `plugins/QuickMountWheel/` while the game is closed. The mod never deletes legacy files.

With Kerosene, also install Quick-Mount-Wheel-1.2.0-6Mods-Kerosene.zip. This small file goes to `mods`, next to Kerosene.asi, and shows the settings of the mod in the Addons menu of Kerosene.

See docs/en.pdf inside the ZIP for controls.
