// Les notes de l'arme (Degats, Precision, Portee, Maniabilite) : ce que le panneau de la roue montre, et les effets que le jeu range sur la fiche
// de l'arme et de chaque piece. Places lues dans les fonctions 143E9DE50 et 14194E730 du jeu 1.0.2.1 et dans le releve de la roue.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <vector>
#include "montage.hpp"
namespace effets {
using montage::peek;
struct Effect { uint32_t w[7] = {}; }; // numero, 4, 8, valeur (reel), 10, 14, 18
struct Meter { uint32_t label = 0; float low = 0, value = 0, high = 0, shown = 0; uint64_t at = 0; };
inline std::vector<Effect> of(uint32_t item) {
    std::vector<Effect> all;
    const uint64_t base = peek<uint64_t>(montage::g_base + 0xABB75A0), rows = peek<uint64_t>(base + 0x58), list = peek<uint64_t>(base + 0x30);
    uint32_t low = 0, high = peek<uint16_t>(base + 0x60);
    const uint32_t end = high, count = peek<uint16_t>(base + 0x38);
    while (low < high) { const uint32_t m = (low + high) / 2; if (peek<uint32_t>(rows + m * 0x68ull) < item) low = m + 1; else high = m; }
    if (low >= end || peek<uint32_t>(rows + low * 0x68ull) != item) return all;
    const uint64_t ids = peek<uint64_t>(rows + low * 0x68ull + 0x58);
    const uint32_t n = peek<uint16_t>(rows + low * 0x68ull + 0x60);
    for (uint32_t i = 0; i < n && i < 64; ++i) {
        const uint32_t id = peek<uint32_t>(ids + i * 4ull);
        uint32_t a = 0, b = count;
        while (a < b) { const uint32_t m = (a + b) / 2; if (peek<uint32_t>(list + m * 28ull) < id) a = m + 1; else b = m; }
        Effect e; e.w[0] = id;
        if (a < count && peek<uint32_t>(list + a * 28ull) == id) e = peek<Effect>(list + a * 28ull);
        all.push_back(e);
    }
    return all;
}
inline std::vector<Meter> panel(uint64_t root) {
    std::vector<Meter> all;
    const uint64_t data = peek<uint64_t>(root + 0x168), list = peek<uint64_t>(data + 0x98), rows = peek<uint64_t>(list + 8);
    const uint32_t n = peek<uint32_t>(rows + 8);
    for (uint32_t i = 0; i < n && i < 16; ++i) {
        const uint64_t e = peek<uint64_t>(rows + 0x28 + i * 8ull), m = peek<uint64_t>(e + 8);
        if (peek<uint32_t>(e + 16) != 0x595E9DB1) continue; // une jauge
        all.push_back({peek<uint32_t>(m + 8), peek<float>(m + 0xC), peek<float>(m + 0x10), peek<float>(m + 0x18), peek<float>(m + 0x28), m});
    }
    return all;
}
// Le calcul du jeu, verifie sur 12 valeurs (essai 7) : note = (valeur de l'arme + somme des effets des pieces montees) / 10.
struct Kind { uint32_t label, effect; };
constexpr Kind kKinds[4] = {{0x11C4AAB3, 0x274FD2E4}, {0xE6802F30, 0x923A16FE}, {0xF0F0D04D, 0x0E0EA75B}, {0x7E67E7AB, 0x1D7F9A9E}}; // degats, precision, maniabilite, portee
using Notes = std::array<float, 4>;
inline const Notes& given(uint32_t item) { // lu une seule fois par objet
    static std::map<uint32_t, Notes> known;
    const auto [at, first] = known.try_emplace(item, Notes{});
    if (first && item) for (const Effect& e : of(item)) for (int k = 0; k < 4; ++k) if (e.w[1] == kKinds[k].effect) { float f; memcpy(&f, &e.w[3], 4); at->second[k] += f; }
    return at->second;
}
inline Notes total(uint32_t weapon, const std::vector<uint32_t>& parts) {
    Notes n = given(weapon);
    for (const uint32_t p : parts) for (int k = 0; k < 4; ++k) n[k] += given(p)[k];
    for (float& v : n) v = std::fmin(10.f, std::fmax(0.f, v / 10));
    return n;
}
inline int kind_of(uint32_t label) { for (int k = 0; k < 4; ++k) if (kKinds[k].label == label) return k; return -1; }

// La jauge du jeu sait montrer un ecart vert ou rouge (ecran info_labeled_stat_meter : StatMeterValue, StatMeterTargetValue, StatValueDifference,
// StatValueDifferenceColor). La place de ces champs dans l'objet se lit dans la description de sa classe : on y cherche leurs noms, et quatre
// places deja connues servent de preuve. Sans cette preuve, rien n'est suppose : ready reste faux.
constexpr uint32_t name(const char* s) {
    uint32_t h = 0;
    for (; *s; ++s) h += (uint8_t)*s, h += h << 10, h ^= h >> 6;
    h += h << 3; h ^= h >> 11; return h + (h << 15);
}
struct Places { bool tried = false, ready = false; int value = 0, target = 0, gap = 0, names = 0, blocks = 0; };
inline Places places(uint64_t meter) {
    constexpr uint32_t kNames[7] = {name("StatLabel"), name("StatMeterMax"), name("MeterNubPosition"), name("StatValueDifferenceColor"),
                                    name("StatMeterValue"), name("StatMeterTargetValue"), name("StatValueDifference")};
    constexpr int kProof[4] = {0x08, 0x18, 0x28, 0x2C};
    Places r; r.tried = true;
    std::vector<uint64_t> hits[7], next{peek<uint64_t>(meter)}, done;
    static uint8_t b[0x800];
    const auto read = [](uint64_t at, void* to, size_t n) { SIZE_T got = 0; return at >= 0x10000 && at < 0x7FFFFFFF0000 && ReadProcessMemory(GetCurrentProcess(), (void*)at, to, n, &got) && got == n; };
    for (int depth = 0; depth < 3 && !next.empty(); ++depth) {
        std::vector<uint64_t> deeper;
        for (const uint64_t at : next) {
            if (r.blocks >= 300) break;
            if (std::find(done.begin(), done.end(), at) != done.end() || !read(at, b, sizeof b)) continue;
            done.push_back(at); ++r.blocks;
            for (size_t i = 0; i + 4 <= sizeof b; i += 4) {
                uint32_t v; memcpy(&v, b + i, 4);
                for (int k = 0; k < 7; ++k) if (v == kNames[k] && std::find(hits[k].begin(), hits[k].end(), at + i) == hits[k].end()) hits[k].push_back(at + i);
            }
            for (size_t i = 0; i < (depth ? 0x100u : 0x88u); i += 8) { uint64_t p; memcpy(&p, b + i, 8); if (p > 0x100000 && p < 0x7FFFFFFF0000 && !(p & 7)) deeper.push_back(p); }
        }
        next.swap(deeper);
    }
    for (const auto& h : hits) r.names += !h.empty();
    if (r.names < 7) return r;
    for (int wide = 4; wide >= 2; wide -= 2) for (int head = 0; head <= 16; head += 8) for (int d = -64; d <= 64; d += 2) {
        const auto place = [&](int k, int want) { // want < 0 : la premiere place plausible
            for (const uint64_t at : hits[k]) {
                const int v = (wide == 4 ? (int)peek<uint32_t>(at + d) : (int)peek<uint16_t>(at + d));
                if (v < 0 || v > 0x40) continue;
                if (want < 0 || v + head == want) return v + head;
            }
            return -1;
        };
        bool good = true;
        for (int k = 0; k < 4 && good; ++k) good = place(k, kProof[k]) == kProof[k];
        if (!good) continue;
        const int v = place(4, -1), t = place(5, -1), g = place(6, -1);
        const auto number = [](int p) { return p == 0x10 || p == 0x1C || p == 0x20; };
        if (number(v) && number(t) && v != t && (g == 0x0C || g == 0x14)) { r.value = v; r.target = t; r.gap = g; r.ready = true; return r; }
    }
    return r;
}

// La ligne MODIF du panneau : _modSlot1 a 7, chacun une image (_modIcon) et un etat (_modItemState : 0 grise, 1 a 6 allume).
// Releve a l'essai 9 : etat en +8, image en +10 ; 2 allumee, 1 grisee.
constexpr int kState = 8;
struct Chip { uint64_t at = 0, icon = 0; };
inline std::vector<Chip> chips(uint64_t root, const std::vector<uint64_t>& icons) {
    std::vector<Chip> all;
    const uint64_t data = peek<uint64_t>(root + 0x168);
    const auto has = [&](uint64_t p) {
        if (p < 0x100000 || p > 0x7FFFFFFF0000 || (p & 7)) return false;
        if (const uint64_t v = peek<uint64_t>(p + 0x10); v && peek<uint32_t>(p + kState) <= 6 && std::find(icons.begin(), icons.end(), v) != icons.end()) {
            if (std::none_of(all.begin(), all.end(), [&](const Chip& c) { return c.at == p; })) all.push_back({p, v});
            return true;
        }
        return false;
    };
    for (int i = 0; i < 0x200; i += 8) if (const uint64_t p = peek<uint64_t>(data + i); p > 0x100000 && !has(p)) has(peek<uint64_t>(p + 8));
    return all;
}
} // namespace effets
