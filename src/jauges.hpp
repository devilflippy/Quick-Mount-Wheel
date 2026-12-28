#pragma once
#include "effets.hpp"
#include "page.hpp"

namespace jauges {
// GTA 1.0.2.1, panneau 595E9DB1. Seule la paire d'affichage est temporaire.
using Pair = std::array<float, 2>;
struct Line {
    uint64_t address{};
    float base{};
    Pair last{};
    void set(const effets::Meter& m, float now, float next, page::Tell field, page::Tell refresh) {
        if (!m.at || m.high != 10 || !(m.value >= 0 && m.value <= 10)) return;
        const Pair initial{m.value,m.value};
        Pair current{};
        if (!page::copy(m.at+0x1C,&current,sizeof current)) return;
        if (address != m.at || base != m.value || last != current) {
            *this = {};
            if (current != initial) return; // autre comparaison du jeu
        }
        if (!(now>=0 && now<=10 && next>=0 && next<=10)) now=next=m.value;
        if (std::fabs(now-m.value)<.05f) now=m.value;
        if (std::fabs(next-now)<.05f) next=now;
        Pair target{now,next};
        if (target == current) return;
        if (page::peek<uint32_t>(m.at+8)!=m.label || page::peek<float>(m.at+0x14)!=0) return;
        if (!page::write(m.at+0x1C,&target,sizeof target)) return;
        *this = {m.at,m.value,target};
        if (current[0]!=now) field(m.at+0x1C);
        if (current[1]!=next) field(m.at+0x20);
        refresh(m.at);
    }
};
}
