// QuickMountWheel : le cercle de la roue, sans les bouts de trait vers les deux places vides de gauche (demande de DevilFlippy, 26/12).
// La mise en page du jeu (MV_HudQuickSelect) dessine le cercle d'un seul bloc (PATH_BackgroundRing0). Une copie en memoire, faite des octets du jeu
// lui-meme, le coupe en deux : les arcs de droite, inchanges, et ceux de gauche, transparents quand WeaponWheelRoot._isInModifyMode vaut 1, par la meme
// conversion que les objets rapides du jeu. La roue normale garde donc son cercle entier. Aucun fichier ni aucun champ du jeu n'est ecrit.
// Lecture du format et adresse de l'ouverture : Neon Weapon Wheel, github.com/lima-ux/neon-weapon-wheel (licence MIT).
#pragma once
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace anneau {
constexpr uint32_t kSize = 1094224;                             // jeu 1.0.2.1
constexpr uint32_t kOpen = 0x028C7780;                          // ouverture des fichiers en memoire
constexpr uint32_t kFull = 0x24AB9, kFullEnd = 0x24EDC;         // le cercle entier : son trace, la fin de son element
constexpr uint32_t kTrunk = 0x99A46, kTrunkEnd = 0x99E56;       // le meme cercle, dans la mise en page de l'inventaire du coffre (SUB_Weapons_Trunk)
constexpr uint32_t kModel = 0x252ED, kModelEnd = 0x25710, kModelLink = 0x2549D, kModelName = 0x254E9, kModelValue = 0x2548F, kModelData = 0x2553C; // un autre cercle, pour modele
constexpr uint32_t kFade = 0x1B0AF, kFadeEnd = 0x1B19C, kFadePath = 0x1B108, kFadeOff = 0x1B173, kFadeOn = 0x1B18C; // transparence selon le mode Personnaliser
inline std::vector<uint8_t>* g_copy = nullptr;                  // gardee : le jeu la lit sur place
inline volatile LONG g_served = 0;
inline bool g_tried = false;
inline std::string arcs(const std::string& all, bool left) {    // chaque arc finit par Z ; ceux de gauche commencent en bas a gauche
    std::string kept;
    for (size_t at = 0; at < all.size();) {
        const size_t z = all.find('Z', at); if (z == std::string::npos) break;
        const std::string arc = all.substr(at, z + 1 - at); at = z + 1;
        float x = 0, y = 0;
        if (sscanf(arc.c_str(), "M%f %f", &x, &y) != 2) return {};
        if ((x < 210 && y > 300) == left) kept += arc;
    }
    return kept;
}
using Bytes = std::vector<uint8_t>;
inline void add(Bytes& to, const Bytes& from, uint32_t a, uint32_t b) { to.insert(to.end(), from.begin() + a, from.begin() + b); }
inline void add_text(Bytes& to, const std::string& t) { const uint32_t n = (uint32_t)t.size() + 1; const auto* p = (const uint8_t*)&n; to.insert(to.end(), p, p + 4); to.insert(to.end(), t.c_str(), t.c_str() + n); }
inline bool build(const Bytes& game, Bytes& out) {
    const auto is = [&](uint32_t at, const char* t) { return !memcmp(&game[at], t, strlen(t)); };
    const auto num = [&](uint32_t at) { int64_t v; memcpy(&v, &game[at], 8); return v; };
    if (game.size() != kSize || !is(0, "RBF0") || !is(kModelName, "PATH_BackgroundRing2") || !is(kFadePath, "WeaponWheelRoot._isInModifyMode")) return false;
    uint32_t full, old; memcpy(&full, &game[kFull - 4], 4); memcpy(&old, &game[kModelData - 4], 4);
    if (num(kModelValue) != 2 || num(kFadeOff) != 100 || num(kFadeOn) != 30 || full > 4000 || old > 4000 || game[kFull] != 'M' || game[kModelData] != 'M') return false;
    for (const uint32_t end : {kFullEnd, kTrunkEnd, kModelEnd, kModelLink, kFadeEnd}) if (game[end - 2] != 0xFF || game[end - 1] != 0xFF) return false;
    const std::string data((const char*)&game[kFull], strnlen((const char*)&game[kFull], full)), left = arcs(data, true), right = arcs(data, false);
    if (left.empty() || right.empty() || left.size() + right.size() != data.size()) return false;
    uint32_t trunk; memcpy(&trunk, &game[kTrunk - 4], 4);
    if (trunk != full || memcmp(&game[kTrunk], &game[kFull], full)) return false;
    Bytes my = game; // les valeurs changees gardent leur taille
    const int64_t zero = 0, usual = 30; // 30 : l'opacite du cercle du jeu
    memcpy(&my[kModelValue], &zero, 8); my[kModelName + 19] = '9'; memcpy(&my[kFadeOff], &usual, 8); memcpy(&my[kFadeOn], &zero, 8);
    out.clear(); out.reserve(game.size() + 4096);
    add(out, game, 0, kFull - 4); add_text(out, right); add(out, game, kFull + full, kFullEnd);
    const auto faded = [&] { add(out, my, kModel, kModelLink); add(out, my, kFade, kFadeEnd); add(out, my, kModelLink, kModelData - 4); add_text(out, left); add(out, my, kModelData + old, kModelEnd); };
    faded(); add(out, game, kFullEnd, kTrunk - 4); add_text(out, right); add(out, game, kTrunk + trunk, kTrunkEnd); // la roue, puis le coffre
    faded(); add(out, game, kTrunkEnd, kSize);
    return true;
}
using Open = int64_t (*)(void*, const char*, bool);
inline Open g_open = nullptr;
inline bool parse(const char* name, uint64_t& at, uint32_t& size, char* tail, size_t cap) { // memory:$<adresse>,<taille>,<qui>:<nom>
    __try {
        if (!name || strncmp(name, "memory:$", 8)) return false;
        char* end = nullptr; at = strtoull(name + 8, &end, 16);
        if (!end || *end != ',') return false;
        size = strtoul(end + 1, &end, 10);
        const char* c = strchr(end, ':'); snprintf(tail, cap, "%s", c ? c + 1 : "");
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
inline bool take(void* to, uint64_t from, size_t n) { __try { memcpy(to, (const void*)from, n); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
inline SRWLOCK g_lock = SRWLOCK_INIT;
inline int64_t open(void* self, const char* name, bool only_read) {
    uint64_t at = 0; uint32_t size = 0; char tail[256];
    if (only_read && parse(name, at, size, tail, sizeof tail) && size == kSize) {
        AcquireSRWLockExclusive(&g_lock);
        if (!g_tried) {
            g_tried = true; std::vector<uint8_t> game(size); auto* ours = new std::vector<uint8_t>;
            if (take(game.data(), at, size) && build(game, *ours)) g_copy = ours; else delete ours;
        }
        ReleaseSRWLockExclusive(&g_lock);
        if (g_copy) {
            char ours[400]; snprintf(ours, sizeof ours, "memory:$0x%llX,%zu,0:%s", (unsigned long long)g_copy->data(), g_copy->size(), tail);
            if (const int64_t r = g_open(self, ours, only_read); r >= 0) { InterlockedIncrement(&g_served); return r; }
        }
    }
    return g_open(self, name, only_read);
}
inline bool install(uint64_t base, HMODULE self, int (*hook)(HMODULE, void*, void*, void**, const void*, int), bool leave_check) {
    static const uint8_t start[] = {0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x20};
    uint8_t now[sizeof start];
    if (!base || !hook || !take(now, base + kOpen, sizeof now) || memcmp(now, start, sizeof start)) return false; // autre version du jeu : rien
    return hook(self, (void*)(base + kOpen), (void*)&open, (void**)&g_open, leave_check ? start : nullptr, leave_check ? (int)sizeof start : 0) > 0;
}
} // namespace anneau
