// Every setting of Quick Mount Wheel: where it is, its default value, and its names up to 1.0.3. Included by settings.hpp.
#pragma once
namespace settings {
inline constexpr Entry kEntries[] = {
    {"General", "Language", "auto", "Langue/Langue"},
    {"Customize", "TrunkOnly", "0", "Options.Customization.Workshop/CoffreSeulement"},
    {"Customize", "TrunkWorkshop", "1", "Options.Customization.Workshop/AtelierCoffre|Options/AtelierCoffre"},
    {"Customize", "TrunkParts", "1", ""},
    {"Customize", "LockFirstOptic", "1", "Options.Customization.Optics/VerrouViseur|Options/VerrouViseur"},
    {"Customize", "RemoveLastOptic", "0", "Options.Customization.Optics/RetraitViseur|Options/RetraitViseur"},
    {"Customize", "Presets", "1", "Options.Customization.Shortcuts/Prereglages|Options/Prereglages"},
    {"Customize", "RestorePart", "1", "Options.Customization.Shortcuts/DernierePiece|Options/DernierePiece"},
    {"Display", "StateIcons", "1", "Options.Display.Icons/StateIcons"},
    {"Display", "StatBars", "1", "Options.Display.Statistics/Statistiques|Options/Statistiques"},
    {"Display", "HiddenGunStats", "1", "Options.Display.Statistics/FicheDissimulee|Options/FicheDissimulee"},
    {"Display", "ConcealmentEyes", "1", "Options.Display.Icons/ConcealmentEyes"},
    {"Preview", "Show", "1", "Options.Display.WeaponPreview/Afficher|Arme3D/Afficher"},
    {"Preview", "Position", "4", "Arme3D/Zone"},
    {"Preview", "Size", "0.98", "Arme3D/Remplissage"},
    {"Preview", "Angle", "0.20", "Arme3D/Angle"},
    {"Preview", "Background", "1", "Arme3D/Fond"},
    {"Preview", "Sharp", "1", "Options.Display.WeaponPreview/Nette|Arme3D/Nette"},
    {"Preview", "Light", "1", "Options.Display.WeaponPreview/Lampe|Arme3D/Lampe"},
    {"Preview", "LightStrength", "25", "Arme3D/Eclairage"},
    {"Preview", "AvoidObstacles", "1", "Options.Display.WeaponPreview/DevantObstacles|Arme3D/DevantObstacles"},
    {"Mouse", "MouseSelection", "1", "Options.Controls.Mouse/Souris|Touches/Souris"},
    {"Mouse", "MouseSensitivity", "100", "Options.Controls.Mouse/MouseSensitivity"},
    {"Keyboard", "OpenWheel", "Tab", "Touches/Tenir"},
    {"Keyboard", "OpenCustomize", "Mouse1", "Touches/Ouvrir"},
    {"Keyboard", "PreviousPart", "auto", "Touches/PiecePrecedente"},
    {"Keyboard", "NextPart", "auto", "Touches/PieceSuivante"},
    {"Keyboard", "Confirm", "Space", "Touches/Valider"},
    {"Keyboard", "RestorePart", "F", "Touches/DernierePiece"},
    {"Keyboard", "Preset1", "1", "Touches/Prereglage1"},
    {"Keyboard", "Preset2", "2", "Touches/Prereglage2"},
    {"Keyboard", "Preset3", "3", "Touches/Prereglage3"},
    {"Keyboard", "PreviousSlot", "None", "Touches/Precedent"},
    {"Keyboard", "NextSlot", "None", "Touches/Suivant"},
    {"Keyboard", "SwitchPage", "Mouse2", ""},
    {"Keyboard", "Suppressor", "R", "Touches/Silencieux"},
    {"Keyboard", "Flashlight", "Up", "Touches/Lampe"},
    {"Keyboard", "Items", "Mouse2", "Touches/Objets"},
    {"Keyboard", "Close", "Ctrl, Esc", "Touches/Fermer"},
    {"Controller", "Enabled", "1", "Options.Controls.Controller/Active|Manette/Active"},
    {"Controller", "ButtonSymbols", "auto", "Manette/Symboles"},
    {"Controller", "OpenWheel", "LB", "Manette/Tenir"},
    {"Controller", "OpenCustomize", "A", "Manette/Ouvrir"},
    {"Controller", "PreviousPart", "DpadLeft", "Manette/PiecePrecedente"},
    {"Controller", "NextPart", "DpadRight", "Manette/PieceSuivante"},
    {"Controller", "Confirm", "A", "Manette/Valider"},
    {"Controller", "RestorePart", "DpadDown", "Manette/DernierePiece"},
    {"Controller", "Preset1", "Y", "Manette/Prereglage1"},
    {"Controller", "Preset2", "None", "Manette/Prereglage2"},
    {"Controller", "Preset3", "None", "Manette/Prereglage3"},
    {"Controller", "PreviousSlot", "None", "Manette/Precedent"},
    {"Controller", "NextSlot", "None", "Manette/Suivant"},
    {"Controller", "SwitchPage", "RB", ""},
    {"Controller", "Suppressor", "X", "Manette/Silencieux"},
    {"Controller", "Flashlight", "DpadUp", "Manette/Lampe"},
    {"Controller", "Items", "RB", "Manette/Objets"},
    {"Controller", "Close", "B", "Manette/Fermer"},
    {"OpticMounts", "*", "", "Adaptateurs/*"}, // a gun missing here follows regles::kMounts
    {"Advanced", "DirectMounting", "1", "Options.Customization.Mounting/Direct|Montage/Direct"},
    {"Advanced", "LimitWheelTo60FPS", "0", "Options.Display.FramePacing/LimiteRoue60|Options/LimiteRoue60"},
    {"Advanced", "PhotoIcons", "0", "Icones/Photos"}, // for trials, neither in the template nor in the menu
    {"Cheats", "UnlockAllParts", "0", "Options.Customization.Cheats/ToutesLesPieces|Options/ToutesLesPieces"},
};
inline constexpr const char* kLists[] = {""}; // sections whose lines are the player's own: none here
inline std::string inherited(const char* ini, const Entry& e, const char* key) {
    std::string v = older(ini, e, key);
    if (!strcmp(e.section, "Controller") && !strcmp(e.key, "OpenCustomize") && !_stricmp(v.c_str(), "RT")) v.clear(); // the wrong default of 1.0.3, see touches.hpp
    return v;
}
} // namespace settings
