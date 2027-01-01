// QuickMountWheel : ce que la roue retient d'une partie a l'autre, par modele d'arme : la piece portee avant dans chaque emplacement, et trois prereglages.
// Un petit fichier texte a cote du module, ecrit seulement quand quelque chose change :
//   AVANT arme emplacement piece
//   NOM arme numero texte                      nom donne par le joueur a un prereglage
//   PRE arme numero emplacement piece          piece 0 : emplacement vide
#pragma once
#include <cstdio>
#include <map>
#include <string>
#include "roue.hpp"

namespace memoire {
constexpr int kPresets = 3;
using Set = std::map<uint32_t, uint32_t>; // emplacement -> piece
struct Memory {
    std::map<uint32_t, Set> before;
    std::map<uint32_t, Set> preset[kPresets];
    std::map<uint32_t, std::string> title[kPresets];
    std::wstring path;

    void load(FILE* f) {
        before.clear(); for (auto& p : preset) p.clear(); for (auto& t : title) t.clear();
        char line[200], name[160]; uint32_t w, s, part; int n;
        while (fgets(line, sizeof line, f)) {
            if (sscanf(line, "AVANT %x %x %x", &w, &s, &part) == 3) before[w][s] = part;
            else if (sscanf(line, "NOM %x %d %159[^\r\n]", &w, &n, name) == 3 && n >= 1 && n <= kPresets) title[n - 1][w] = name;
            else if (sscanf(line, "PRE %x %d %x %x", &w, &n, &s, &part) == 4 && n >= 1 && n <= kPresets) preset[n - 1][w][s] = part;
        }
    }
    void write(FILE* f) const {
        for (const auto& [w, set] : before) for (const auto& [s, part] : set) fprintf(f, "AVANT %08X %08X %08X\n", w, s, part);
        for (int n = 0; n < kPresets; ++n) for (const auto& [w, s] : title[n]) fprintf(f, "NOM %08X %d %s\n", w, n + 1, s.c_str());
        for (int n = 0; n < kPresets; ++n) for (const auto& [w, set] : preset[n]) for (const auto& [s, part] : set) fprintf(f, "PRE %08X %d %08X %08X\n", w, n + 1, s, part);
    }
    bool save() const { // d'abord a cote, puis a la place : jamais un fichier a moitie ecrit
        if (path.empty()) return false;
        const std::wstring fresh = path + L".neuf";
        FILE* f = _wfopen(fresh.c_str(), L"w");
        if (!f) return false;
        write(f);
        const bool whole = !ferror(f);
        return (fclose(f) == 0) && whole && MoveFileExW(fresh.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING);
    }
};
inline bool owned(const roue::Spot& s, uint32_t part) { return part == s.on || std::find(s.choices.begin(), s.choices.end(), part) != s.choices.end(); }
inline bool stays(const roue::Spot& s, uint32_t part) { return !part && !owned(s, 0); } // le prereglage n'a rien ici, mais la piece montee ne se retire pas : elle reste
inline void keep(roue::Spot& s, uint32_t part) { s.kept = part; s.want(part); }

// Les pieces changees par la page : celles d'avant sont retenues. Vrai si quelque chose a change.
inline bool note(Memory& m, const roue::Wheel& w) {
    bool any = false;
    for (const auto& s : w.spots) if (s.kept != s.on) m.before[w.weapon][s.slot] = s.on, any = true;
    return any;
}
// La piece portee avant dans l'emplacement regarde ; un second appui revient a la piece montee.
inline bool back(const Memory& m, roue::Wheel& w) {
    if (w.hover < 0 || w.hover >= (int)w.spots.size()) return false;
    roue::Spot& s = w.spots[w.hover];
    if (s.kept != s.on) { keep(s, s.on); return true; }
    const auto gun = m.before.find(w.weapon);
    if (gun == m.before.end()) return false;
    const auto it = gun->second.find(s.slot);
    if (it == gun->second.end() || it->second == s.on || !owned(s, it->second)) return false;
    keep(s, it->second);
    return true;
}
inline bool can_back(const Memory& m, const roue::Wheel& w) { // la touche ferait quelque chose
    if (w.hover < 0 || w.hover >= (int)w.spots.size()) return false;
    const roue::Spot& s = w.spots[w.hover];
    if (s.kept != s.on) return true;
    const auto gun = m.before.find(w.weapon);
    if (gun == m.before.end()) return false;
    const auto it = gun->second.find(s.slot);
    return it != gun->second.end() && it->second != s.on && owned(s, it->second);
}
// Sur le terrain, une piece de la deuxieme page differe-t-elle du prereglage ? Elle ne se change qu'au coffre.
inline const uint32_t* far_part(const roue::Wheel& w, const Set& set, uint32_t slot) {
    const auto p = set.find(slot);
    return p != set.end() && p->second && p->second != w.fitted_in(slot) ? &p->second : nullptr;
}
inline bool far_change(const roue::Wheel& w, const Set& set) {
    for (const roue::Place& x : w.far_slots()) if (far_part(w, set, x.slot)) return true;
    return false;
}
// L'arme telle que la page la montre est-elle deja ce prereglage ?
inline bool active(const Memory& m, const roue::Wheel& w, int n) {
    const auto it = m.preset[n].find(w.weapon);
    if (it == m.preset[n].end()) return false;
    for (const auto& s : w.spots) {
        const auto p = it->second.find(s.slot);
        if (p == it->second.end() ? !s.page() : p->second != s.kept && !stays(s, p->second)) return false; // un prereglage d'avant la 1.2.0 ne dit rien des pieces de la deuxieme page
    }
    return !far_change(w, it->second);
}
inline void store(Memory& m, const roue::Wheel& w, int n) { Set& set = m.preset[n][w.weapon]; set.clear(); for (const auto& s : w.spots) set[s.slot] = s.kept; for (const roue::Place& x : w.far_slots()) set[x.slot] = w.fitted_in(x.slot); }
// -1 : prereglage vide ; sinon le nombre de pieces que le joueur n'a pas, laissees comme elles sont
// left : les emplacements a ne pas toucher
inline int recall(const Memory& m, roue::Wheel& w, int n, const std::vector<uint32_t>& left = {}) {
    const auto it = m.preset[n].find(w.weapon);
    if (it == m.preset[n].end()) return -1;
    int missing = 0;
    for (auto& s : w.spots) if (const auto p = it->second.find(s.slot); p != it->second.end() && std::find(left.begin(), left.end(), s.slot) == left.end()) { if (owned(s, p->second)) keep(s, p->second); else if (!stays(s, p->second)) ++missing; }
    for (const roue::Place& x : w.far_slots()) missing += far_part(w, it->second, x.slot) != nullptr;
    w.mend();
    return missing;
}
}
