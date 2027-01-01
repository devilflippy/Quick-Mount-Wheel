// La limite de taille d'Under Cover Carry, si ce module est la : il calcule, la page dessine. Sans lui, ou limite coupee, rien ne
// s'affiche et rien n'est refuse. Calcule seulement quand l'assemblage montre change.
#pragma once
#include <string>
#include <vector>
#include "roue.hpp"

namespace dissimulation {
enum Eye { none, green, red, cross };
struct Link {
    int (*open_)() = nullptr;
    int (*weapon_)(uint32_t, const uint32_t*, int, char*, int) = nullptr;
    int (*part_)(uint32_t, const uint32_t*, int, uint32_t, uint32_t) = nullptr;
    bool active = false, shown = false;
    bool linked = false;            // Under Cover Carry est la : la page dit alors quelles crosses se raccourcissent
    std::vector<uint32_t> last;     // l'assemblage du dernier calcul
    Eye gun = none, seen = none;    // l'arme telle que la page la montre ; la piece regardee
    std::vector<Eye> fitted;        // les pieces retenues des autres cases, dans l'ordre de la roue
    std::string reason;

    void open(bool eyes) {
        *this = {};
        const auto carry = GetModuleHandleW(L"UnderCoverCarry.asi");
        if (!carry) return;
        linked = true;
        open_ = (decltype(open_))GetProcAddress(carry, "UccConcealOpen");
        weapon_ = (decltype(weapon_))GetProcAddress(carry, "UccConcealWeapon");
        part_ = (decltype(part_))GetProcAddress(carry, "UccConcealPart");
        const int state = open_ && weapon_ && part_ ? open_() : 0;
        active = state & 1; shown = eyes && (state & 2);
    }
    // paires { emplacement, piece } : ce qui est monte, puis la piece voulue dans chaque case de la page
    template <class F> static std::vector<uint32_t> build(const roue::Wheel& w, F part_of) {
        std::vector<uint32_t> out;
        const auto put = [&](uint32_t slot, uint32_t part) {
            for (size_t i = 0; i < out.size(); i += 2) if (out[i] == slot) { out[i + 1] = part; return; }
            out.push_back(slot); out.push_back(part);
        };
        for (const auto& r : w.parts_) if (r.fitted()) put(r.slot(), r.item());
        for (const auto& s : w.spots) put(s.slot, part_of(s));
        return out;
    }
    Eye ask(uint32_t gun_, const std::vector<uint32_t>& pairs, std::string* why = nullptr) const {
        char text[400] = "";
        const Eye e = active ? (Eye)weapon_(gun_, pairs.data(), (int)pairs.size() / 2, text, sizeof text) : none;
        if (why) *why = text;
        return e;
    }
    Eye part(uint32_t gun_, const std::vector<uint32_t>& pairs, uint32_t slot, uint32_t item) const {
        return active && item ? (Eye)part_(gun_, pairs.data(), (int)pairs.size() / 2, slot, item) : none;
    }
    // kept : la piece retenue ; looked : celle que la page montre
    template <class K, class L> void update(const roue::Wheel& w, K kept, L looked) {
        if (!shown) return;
        auto now = build(w, looked);
        now.push_back(w.weapon); now.push_back((uint32_t)w.hover);
        if (now == last) return;
        last = now;
        now.resize(now.size() - 2);
        gun = ask(w.weapon, now, &reason);
        seen = none;
        fitted.assign(w.spots.size(), none);
        for (int i = 0; i < (int)w.spots.size(); ++i) {
            const auto& s = w.spots[i];
            if (i == w.hover) seen = part(w.weapon, now, s.slot, looked(s));
            else fitted[i] = part(w.weapon, now, s.slot, kept(s));
        }
    }
    // Arme cachee : cette piece la ferait depasser. Une piece sans effet reste permise, meme si la tenue a change depuis.
    bool refuses(const roue::Wheel& w, const roue::Spot& s, uint32_t item, std::string& why) const {
        if (!active || !item) return false;
        const auto after = build(w, [&](const roue::Spot& x) { return &x == &s ? item : x.kept; });
        return part(w.weapon, after, s.slot, item) == red && ask(w.weapon, after, &why) != green;
    }
    // Arme cachee : les emplacements d'un prereglage a laisser comme ils sont pour que l'arme reste cachable.
    std::vector<uint32_t> too_big(const roue::Wheel& w, const std::map<uint32_t, uint32_t>& set) const {
        std::vector<uint32_t> left;
        if (!active) return left;
        const auto wanted = [&](const roue::Spot& s) {
            const auto it = set.find(s.slot);
            const bool has = it != set.end() && (it->second == s.on || std::find(s.choices.begin(), s.choices.end(), it->second) != s.choices.end());
            return has && std::find(left.begin(), left.end(), s.slot) == left.end() ? it->second : s.kept;
        };
        for (size_t turn = 0; turn < w.spots.size(); ++turn) {
            const auto all = build(w, wanted);
            if (ask(w.weapon, all) == green) break;
            const auto bad = std::find_if(w.spots.begin(), w.spots.end(), [&](const roue::Spot& s) {
                return wanted(s) != s.kept && part(w.weapon, all, s.slot, wanted(s)) == red;
            });
            if (bad == w.spots.end()) break;
            left.push_back(bad->slot);
        }
        return left;
    }
};
} // namespace dissimulation
