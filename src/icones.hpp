// Nos images de pieces (viseurs vus du tireur, le reste de profil), dessinees par ViceHook sur les cartes de la roue.
#pragma once
#include "modfiles.hpp"
#include <windows.h>
#include <string>

namespace icones {
struct Icon { const char* name; const char* file; int kind = 0; int id = -1; int game = -1; }; // game : le reticule du jeu d'origine, sans notre mod de viseurs
// Nom anglais de la piece dans la table, son fichier, son genre ; la premiere ligne sert aux mires
#define FICHIER(nous, publie) publie
inline Icon g_all[] = {{"", "01-Mire", 1}, {"Stiff Tip Micro", FICHIER("02-RMR", "02")}, {"Flexor Micro", FICHIER("03-FastFire", "03")}, {"Brighthour Micro", FICHIER("04-Razor", "04")}, {"Convert Micro", FICHIER("05-EFLX", "05")},
    {"Stiff Tip Red Dot", FICHIER("06-T2", "06")}, {"Flexor Red Dot", FICHIER("07-MRO", "07")}, {"Convert Holo", FICHIER("08-EOTech", "08")}, {"Brighthour Holo", FICHIER("09-UH1", "09")}, {"Stiff Tip Ranger", FICHIER("10-Ranger", "10")},
    {"Flexor 2×", FICHIER("11-x2", "11")}, {"Flexor 3×", FICHIER("12-x3", "12")}, {"3-9×", FICHIER("13-x3-9", "13")}, {"4-12×", FICHIER("14-x4-12", "14")},
    // releves chez l'armurier sur la M4 ; les autres armes ont des pieces du meme nom, avec un autre numero
    {"Flash Hider", "20-Muzzle-Flash-Hider", 2}, {"Deever Tech Muzzle Brake", "21-Muzzle-Deever-Tech-Brake", 2}, {"Aftermath Muzzle Brake", "22-Muzzle-Aftermath-Brake", 2},
    {"LAB Compensator", "23-Muzzle-LAB-Compensator", 2}, {"Aftermath Suppressor", "24-Muzzle-Aftermath-Suppressor", 2}, {"Deever Tech Suppressor", "25-Muzzle-Deever-Tech-Suppressor", 2},
    {"Treadbound Compact", "30-Grip-Treadbound-Compact", 3}, {"Alpha Defense Compact", "31-Grip-Alpha-Defense-Compact", 3}, {"Treadbound Tactical", "32-Grip-Treadbound-Tactical", 3}, {"Aftermath Tactical", "33-Grip-Aftermath-Tactical", 3},
    {"Brighthour Tactical", "40-Light-Brighthour-Tactical", 4}, {"Aftermath Tactical", "41-Light-Aftermath-Tactical", 4},
    {"20-Round Metal", "50-Mag-20-Metal", 5}, {"20-Round Polymer", "51-Mag-20-Polymer", 5}, {"30-Round Metal", "52-Mag-30-Metal", 5},
    {"30-Round Polymer", "53-Mag-30-Polymer", 5}, {"40-Round Metal", "54-Mag-40-Metal", 5}, {"40-Round Polymer", "55-Mag-40-Polymer", 5}};
inline int (*g_create)(const char*) = nullptr;
inline void (*g_draw)(int, float, float, float, float, float) = nullptr;
inline void (*g_preload)(const int*, int) = nullptr;
inline bool g_photos = false; // non : une icone simple par case, et le reticule seul pour les lunettes (maquette de DevilFlippy, 26/12)
inline std::wstring g_folder; // vide : pas d'images, celles du jeu restent

// Page fermee depuis un moment : les images decodees sont rendues. Leur numero reste bon, et elles sont redecodees a la prochaine ouverture.
inline void (*g_release)(int) = nullptr;
inline int g_ids[2 * std::size(g_all)], g_count = 0;
inline bool g_there = false;
inline void again() { if (!g_there && g_count && g_preload) g_preload(g_ids, g_count); g_there = g_count > 0; }
inline bool drop() { if (!g_there || !g_release) return false; for (int i = 0; i < g_count; ++i) g_release(g_ids[i]); g_there = false; return true; }

// Une seule fois, a la premiere ouverture. Rend le nombre d'images trouvees.
inline int load() {
    int ids[2 * std::size(g_all)], n = 0;
    if (g_folder.empty() || !g_create || !g_draw) return 0;
    for (Icon& i : g_all) {
        if (!g_photos && i.kind) continue;
        const auto one = [&](const wchar_t* head, int& id) {
            const std::wstring path = modfiles::icon(g_folder, head + std::wstring(i.file, i.file + strlen(i.file)) + L".png");
            char utf8[MAX_PATH * 3];
            if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES || !WideCharToMultiByte(CP_UTF8, 0, path.c_str(), -1, utf8, sizeof utf8, nullptr, nullptr)) return;
            if ((id = g_create(utf8)) >= 0) ids[n++] = id;
        };
        if (!i.kind) one(L"\\jeu-", i.game);
    }
    if (n && g_preload) g_preload(ids, n);
    memcpy(g_ids, ids, n * sizeof *ids); g_count = n; g_there = n > 0;
    return n;
}
// Loads the first time, decodes again after drop().
inline void ready() { static bool loaded = false; if (!loaded) { loaded = true; load(); } else again(); }
// L'image d'une piece, -1 sans image. Une lunette se reconnait a un morceau de son nom, les autres pieces au nom entier.
// Un chargeur change de forme avec l'arme : ceux de la M4 ne servent qu'a elle.
inline int of(int kind, const std::string& name, const std::string& weapon, bool vanilla = false) {
    if (kind == 1) return g_all[0].id;
    if (kind == 5 && weapon != "Duke 556") return -1;
    for (size_t i = 1; i < std::size(g_all); ++i) if (g_all[i].kind == kind && (kind ? name == g_all[i].name : name.find(g_all[i].name) != std::string::npos)) return vanilla && g_all[i].game >= 0 ? g_all[i].game : g_all[i].id;
    return -1;
}
// cote de l'image, en hauteurs d'ecran : une bouche ou une lampe est couchee et peut deborder du carre
inline float side(int kind) { return kind == 0 && !g_photos ? .062f : kind == 2 || kind == 4 ? .125f : kind == 3 || kind == 5 ? .095f : .085f; }
}
