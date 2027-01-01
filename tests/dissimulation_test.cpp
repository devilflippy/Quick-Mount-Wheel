// Les yeux et les refus d'une arme cachee, avec un faux Under Cover Carry. Aucun jeu.
#undef NDEBUG
#include "dissimulation.hpp"
#include "prereglages.hpp"
#include <cassert>
#include <cstring>
namespace {
// Le faux calcul : les pieces 1xx comptent pour leurs deux derniers chiffres ; plus de 50 au total, l'arme depasse.
int calls = 0;
int total(const uint32_t* p, int n) { int t = 0; for (int i = 0; i < n; ++i) t += p[2 * i + 1] % 100; return t; }
int fake_open() { return 3; }
int fake_weapon(uint32_t, const uint32_t* p, int n, char* why, int size) { ++calls; const bool ok = total(p, n) <= 50; if (why) snprintf(why, size, "%s", ok ? "" : "Too long"); return ok ? 1 : 2; }
int fake_part(uint32_t, const uint32_t* p, int n, uint32_t slot, uint32_t part) {
    int t = part % 100; for (int i = 0; i < n; ++i) if (p[2 * i] != slot) t += p[2 * i + 1] % 100;
    return part % 100 == 0 ? 0 : t <= 50 ? 1 : 2;
}
dissimulation::Link g;
roue::Spot spot(int kind, uint32_t slot, uint32_t on, std::vector<uint32_t> choices) { roue::Spot s; s.kind = kind; s.slot = slot; s.on = s.kept = on; s.choices = std::move(choices); s.want(on); return s; }
FILE* drawing;
void poly(const float* v, int n, uint32_t c) { fprintf(drawing, "%08X", c); for (int i = 0; i < 2 * n; ++i) fprintf(drawing, " %f", v[i]); fputc('\n', drawing); }
}
int main(int count, char** args) {
    using namespace dissimulation;
    if (count > 1) { // le dessin des trois yeux, pour le regarder hors jeu
        drawing = fopen(args[1], "w"); dessin::g_poly = poly;
        for (int i = 1; i < 4; ++i) dessin::eye((i - 2) * .05f, 0, .017f, i), dessin::eye((i - 2) * .05f, .04f, .0125f, i);
        fclose(drawing); return 0;
    }
    roue::Table table;
    roue::Wheel w; w.table = &table; w.weapon = 7;
    w.spots = {spot(2, 20, 110, {110, 130, 0}), spot(5, 50, 120, {120, 145})};
    const auto kept = [](const roue::Spot& s) { return s.kept; };
    const auto looked = [&](const roue::Spot& s) { return &s - w.spots.data() == w.hover ? s.choices[s.pick] : s.kept; };
    std::string why;
    // Under Cover Carry absent : rien ne s'affiche, rien n'est refuse
    g.open(true); assert(!g.active && !g.shown);
    g.update(w, kept, looked); assert(g.gun == none);
    assert(!g.refuses(w, w.spots[0], 130, why) && g.too_big(w, {{50, 145}}).empty());
    g.open_ = fake_open; g.weapon_ = fake_weapon; g.part_ = fake_part; g.active = g.shown = true;
    // un calcul par changement, pas par image
    g.update(w, kept, looked); assert(g.gun == green && g.reason.empty() && calls == 1);
    for (int i = 0; i < 100; ++i) g.update(w, kept, looked);
    assert(calls == 1);
    w.hover = 1; w.spots[1].want(145); g.update(w, kept, looked);
    assert(calls == 2 && g.gun == red && g.seen == red && g.reason == "Too long" && g.fitted[0] == red);
    // un silencieux 130 passe avec le petit chargeur, un chargeur 145 non
    assert(!g.refuses(w, w.spots[0], 130, why) && !g.refuses(w, w.spots[0], 0, why));
    assert(g.refuses(w, w.spots[1], 145, why) && why == "Too long");
    // prereglage : seule la piece de trop est laissee
    memoire::Memory m; m.preset[0][7] = {{20, 130}, {50, 145}};
    prereglages::Panel p; p.too_big = [](const roue::Wheel& x, const memoire::Set& set) { return g.too_big(x, set); };
    p.show(m, w, 0);
    assert(p.again(m, w) == prereglages::Panel::nothing && p.state == prereglages::problem);
    assert(!p.missing.empty() && p.missing.back().why == roue::Wheel::concealed);
    assert(prereglages::reason(table, p.missing.back()) == "too big for the hidden weapon");
    assert(p.accept(m, w) == prereglages::Panel::partly);
    { const auto all = Link::build(w, kept); assert(total(all.data(), (int)all.size() / 2) <= 50); }
    // le meme sans arme cachee : tout est monte
    p.too_big = nullptr; p.show(m, w, 0);
    assert(p.again(m, w) == prereglages::Panel::loaded && w.spots[0].kept == 130 && w.spots[1].kept == 145);
    static_assert(uniques::has(0xE2E00556) && uniques::has(0x2C65966E) && !uniques::has(0xD92E72FA)); // Scrapper et Pete ; pas la crosse de Pete
    puts("Dissimulation : yeux, refus et prereglages OK");
}
