// QuickMountWheel : le panneau d'un prereglage, en haut a gauche de la page. Une touche l'ouvre, la meme le charge ; sinon charger, remplacer, renommer.
// Ici : ce que le panneau sait, decide et dessine. Les touches viennent de page.cpp.
#pragma once
#include "memoire.hpp"
#include "dessin.hpp"

namespace prereglages {
enum State { closed, menu, sure, problem, naming };
enum Choice { load, replace, rename_, save, yes, no, rest, cancel };
constexpr const char* kWords[] = {"Load", "Replace", "Rename", "Save", "Replace", "Cancel", "Install the rest", "Cancel"};
struct Missing { uint32_t part; roue::Wheel::Why why; uint32_t base; int kind = 0; };
constexpr size_t kLongest = 24; // lettres d'un nom

struct Panel {
    State state = closed;
    int n = 0, at = 0;
    std::vector<int> choices;
    std::vector<Missing> missing;
    std::wstring typed;
    float slide = 0;
    std::vector<uint32_t> (*too_big)(const roue::Wheel&, const memoire::Set&) = nullptr; // arme cachee : les emplacements qui la feraient depasser
    std::vector<uint32_t> left;
    bool pad = false;  // a la manette : pas de clavier, donc pas de nom a ecrire
    bool free = false; // la touche de la roue peut etre lachee pendant l'ecriture

    bool open() const { return state != closed; }
    void close() { state = closed; missing.clear(); choices.clear(); }
    void go(State s, std::vector<int> c, int first = 0) { state = s; choices = std::move(c); at = first; slide = 0; }
    static const memoire::Set* of(const memoire::Memory& m, const roue::Wheel& w, int n) { const auto it = m.preset[n].find(w.weapon); return it == m.preset[n].end() ? nullptr : &it->second; }
    const memoire::Set* set(const memoire::Memory& m, const roue::Wheel& w) const { return of(m, w, n); }
    void show(const memoire::Memory& m, const roue::Wheel& w, int number) {
        n = number; missing.clear();
        if (set(m, w)) go(menu, pad ? std::vector<int>{load, replace} : std::vector<int>{load, replace, rename_}); else go(menu, {save});
    }
    void turn(int by) { const int k = (int)choices.size(); if (k) at = ((at + by) % k + k) % k; }
    void mouse(float dy) { slide += dy; while (slide > .035f) slide -= .035f, at = std::min(at + 1, std::max((int)choices.size() - 1, 0)); while (slide < -.035f) slide += .035f, at = std::max(at - 1, 0); }
    // la piece du prereglage, montree par l'apercu ; faux : l'emplacement reste comme il est
    bool preview(const memoire::Memory& m, const roue::Wheel& w, const roue::Spot& s, uint32_t& part) const {
        if (state != menu && state != problem && state != naming) return false;
        const memoire::Set* p = set(m, w);
        if (!p) return false;
        const auto it = p->find(s.slot);
        if (it == p->end() || !memoire::owned(s, it->second)) return false;
        part = it->second;
        return true;
    }
    static std::vector<Missing> lacking(const memoire::Memory& m, const roue::Wheel& w, int n) {
        std::vector<Missing> out;
        if (const memoire::Set* p = of(m, w, n)) for (const auto& s : w.spots) if (const auto it = p->find(s.slot); it != p->end() && !memoire::owned(s, it->second) && !memoire::stays(s, it->second)) {
            Missing x{it->second, roue::Wheel::absent, 0};
            x.why = w.why(s, it->second, x.base); x.kind = s.kind;
            out.push_back(x);
        }
        if (const memoire::Set* p = of(m, w, n)) for (const roue::Place& x : w.far_slots()) if (const uint32_t* part = memoire::far_part(w, *p, x.slot)) out.push_back({*part, roue::Wheel::trunk, 0, x.kind});
        return out;
    }
    enum Done { nothing, loaded, partly, saved, renamed };
    Done load_now(const memoire::Memory& m, roue::Wheel& w, bool anyway) {
        if (!set(m, w)) return nothing;
        missing = lacking(m, w, n);
        left = too_big ? too_big(w, *set(m, w)) : std::vector<uint32_t>{};
        for (const auto& s : w.spots) if (std::find(left.begin(), left.end(), s.slot) != left.end())
            missing.push_back({set(m, w)->at(s.slot), roue::Wheel::concealed, 0, s.kind});
        if (!missing.empty() && !anyway) { go(problem, {rest, cancel}); return nothing; }
        const bool all = missing.empty();
        memoire::recall(m, w, n, left); close();
        return all ? loaded : partly;
    }
    Done again(const memoire::Memory& m, roue::Wheel& w) { return state == menu ? load_now(m, w, false) : nothing; } // la meme touche une seconde fois
    Done accept(memoire::Memory& m, roue::Wheel& w) {
        if (at < 0 || at >= (int)choices.size()) return nothing;
        switch (choices[at]) {
        case load: return load_now(m, w, false);
        case rest: return load_now(m, w, true);
        case replace: go(sure, {yes, no}, 1); return nothing; // « Annuler » d'abord : deux appuis ne remplacent rien
        case save: case yes: m.title[n].erase(w.weapon); memoire::store(m, w, n); close(); return saved; // un autre contenu : l'ancien nom ne vaut plus
        case rename_: typed = wide(name(m, w)); go(naming, {}); return nothing;
        default: if (state == sure) show(m, w, n); else close(); return nothing;
        }
    }
    void back(const memoire::Memory& m, const roue::Wheel& w) { if (state == menu) close(); else show(m, w, n); }
    std::string name(const memoire::Memory& m, const roue::Wheel& w) const { const auto it = m.title[n].find(w.weapon); return it == m.title[n].end() ? "" : it->second; }
    void type(wchar_t c) { if (c == 8) { if (!typed.empty()) typed.pop_back(); } else if (c >= 32 && c != 127 && typed.size() < kLongest) typed += c; }
    Done named(memoire::Memory& m, const roue::Wheel& w) {
        while (!typed.empty() && typed.back() == L' ') typed.pop_back();
        while (!typed.empty() && typed.front() == L' ') typed.erase(0, 1);
        if (typed.empty()) m.title[n].erase(w.weapon); else m.title[n][w.weapon] = utf8(typed); // vide : le nom automatique revient
        show(m, w, n);
        return renamed;
    }
    static std::string utf8(const std::wstring& s) { char t[4 * kLongest + 8]; const int k = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), t, sizeof t, nullptr, nullptr); return std::string(t, k > 0 ? k : 0); }
    static std::wstring wide(const std::string& s) { wchar_t t[128]; const int k = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), t, 128); return std::wstring(t, k > 0 ? k : 0); }
};
// « ×3-9 + silencieux », d'apres les pieces
inline std::string automatic(const roue::Table& t, const roue::Wheel& w, const memoire::Set& set) {
    std::string out;
    const auto add = [&](const std::string& s) { out += (out.empty() ? "" : " + ") + s; };
    for (const auto& s : w.spots) {
        const auto it = set.find(s.slot);
        const uint32_t part = it == set.end() ? 0 : it->second;
        const auto n = t.names.find(part);
        const std::string name = part && n != t.names.end() ? n->second : "";
        const auto has = [&](const char* x) { return name.find(x) != std::string::npos; };
        if (s.kind == 0 && !part) add(t.say("Iron Sights"));
        else if (s.kind == 0) {
            const size_t x = name.find("×"), a = x == std::string::npos ? x : name.rfind(' ', x);
            add(x != std::string::npos ? "×" + name.substr(a == std::string::npos ? 0 : a + 1, x - (a == std::string::npos ? 0 : a + 1)) : t.say(has("Micro") ? "Micro" : has("Holo") ? "Holo" : "Red Dot"));
        }
        else if (s.kind == 2 && has("Suppressor")) add(t.say("Suppressor"));
        else if (s.kind == 3 && part) add(t.say("Foregrip"));
        else if (s.kind == 4 && part) add(t.say("Light"));
    }
    return out;
}
inline std::string reason(const roue::Table& t, const Missing& m) {
    if (m.why == roue::Wheel::concealed) return t.say("too big for the hidden weapon");
    if (m.why == roue::Wheel::trunk) return t.say("Only at the trunk");
    if (m.why == roue::Wheel::adapter) return t.say("adapter to be fitted at the gun shop");
    if (m.why == roue::Wheel::clash) for (const regles::Base& b : regles::kBases) if (b.part == m.base) return t.say("does not fit:") + " " + t.say(b.slot) + " " + t.say(b.name);
    return t.say(m.why == roue::Wheel::clash ? "does not fit this weapon as it is" : "not owned");
}
// Panneau ferme : les trois prereglages et leur nom. Memes couleurs que les icones des cases : blanc quand il est monte, sombre sinon.
inline void list(const memoire::Memory& m, const roue::Wheel& w, const roue::Table& t, const touches::Keys& keys, int held, float part) {
    using namespace dessin;
    const float left = -g_ratio / 2 + .0174f, wide = .235f, high = .034f;
    const auto line = [&](const std::string& s, float x, float y, float k, float most, uint32_t c, bool edge) {
        const std::string u = capitals(s); const float q = width(u.c_str(), k), z = q > most ? most / q : 1;
        text(u.c_str(), x, y - k * z * .62f, k * z, c, 0, edge);
        return std::min(q, most);
    };
    if (keys.on_pad ? keys.pad[touches::preset1].empty() : keys.of[touches::preset1].empty() && keys.of[touches::preset2].empty() && keys.of[touches::preset3].empty()) return;
    float y = -.2700f, x = left;
    if (keys.on_pad) x += key(keys.pad[touches::preset1][0], x, y, true) + .006f; // un seul bouton pour les trois
    x += line(say("Presets"), x, y, .0195f, .13f, kWhite, true) + .008f;
    line(say("Hold"), x, y, .0155f, left + wide - x, 0xC8C8CCFF, true);
    y += .034f;
    for (int n = 0; n < memoire::kPresets; ++n, y += high + .003f) {
        const memoire::Set* set = Panel::of(m, w, n);
        const bool on = memoire::active(m, w, n);
        box(left - .006f, y - high / 2, wide, high, on ? kWhite : set ? 0x15151CC8 : 0x15151C70);
        if (n == held) box(left - .006f, y + high / 2 - .004f, wide * part, .004f, kTeal);
        float at = left;
        if (keys.on_pad) line(std::to_string(n + 1), at + .006f, y, .0195f, .02f, on ? kInk : 0xC8C8CCFF, false), at += .024f;
        else at += (keys.of[touches::preset1 + n].empty() ? 0 : key(keys.of[touches::preset1 + n][0], at, y, true)) + .009f;
        const auto it = m.title[n].find(w.weapon);
        std::string name = it != m.title[n].end() ? it->second : set ? automatic(t, w, *set) : say("Preset empty");
        line(name, at, y, .0180f, left + wide - .014f - at, on ? kInk : set ? 0xD8D8DCFF : 0x9A9AA0FF, false);
    }
}
inline void draw(const Panel& p, const memoire::Memory& m, const roue::Wheel& w, const roue::Table& t, const touches::Keys& keys) {
    using namespace dessin;
    const float left = -g_ratio / 2 + .0174f, wide = p.state == problem ? .56f : .40f, size = .0195f;
    const auto line = [&](const std::string& s, float x, float y, float k, float most, uint32_t c, bool edge = true) { // calee a gauche
        const std::string u = capitals(s); const float q = width(u.c_str(), k), z = q > most ? most / q : 1;
        text(u.c_str(), x, y - k * z * .62f, k * z, c, 0, edge);
    };
    const int rows = p.state == naming ? 2 + p.free : (int)p.choices.size() + (p.state == problem ? (int)p.missing.size() + 1 : p.state == sure ? 1 : 0);
    float y = -.2632f;
    box(left - .006f, y - .020f, wide, .046f + .028f * rows, 0x15151CD8);
    const int k = touches::preset1 + p.n;
    float x = left + .004f;
    if (keys.on_pad) { // un seul bouton pour les trois : gauche et droite passent de l'un a l'autre
        x += key(manette::Left, x, y, true) + .005f;
        const std::string which = std::to_string(p.n + 1) + "/" + std::to_string(memoire::kPresets);
        line(which, x, y, .024f, .05f, kWhite); x += width(which.c_str(), .024f) + .005f;
        x += key(manette::Right, x, y, true) + .008f;
    } else if (!keys.of[k].empty()) x += key(keys.of[k][0], x, y, true) + .008f;
    const memoire::Set* set = p.set(m, w);
    std::string name = p.name(m, w);
    if (name.empty()) name = set ? automatic(t, w, *set) : say("Preset empty");
    line(name, x, y, .024f, left + wide - .018f - x, kTeal);
    y += .034f;
    const float in = left + .008f, room = wide - .024f;
    if (p.state == naming) {
        box(in - .004f, y - .013f, room, .026f, 0xFFFFFF24);
        const std::string typed = Panel::utf8(p.typed);
        line(typed + (GetTickCount64() / 400 % 2 ? "_" : " "), in, y, size, room - .008f, kWhite);
        y += .030f;
        float at = in;
        at += key(VK_RETURN, at, y, true) + .005f; line(say("Save"), at, y, .017f, .1f, kWhite); at += std::min(.1f, width(capitals(say("Save")).c_str(), .017f)) + .016f;
        at += key(VK_ESCAPE, at, y, true) + .005f; line(say("Cancel"), at, y, .017f, .1f, kWhite);
        if (p.free) line(say("The wheel key can be released"), in, y + .028f, .0165f, room, 0xC8C8CCFF);
        return;
    }
    if (p.state == problem) {
        line(say("These parts cannot be fitted:"), in, y, size, room, 0xFF8A70FF); y += .028f;
        for (const Missing& x_ : p.missing) { line((x_.kind == 3 || x_.kind == 4 || x_.kind >= roue::kKinds ? t.say(roue::kKindName[x_.kind]) + " " : "") + t.name(x_.part) + " : " + reason(t, x_), in, y, .0175f, room, kWhite); y += .028f; }
    }
    if (p.state == sure) { line(say("Replace this preset with the weapon as shown?"), in, y, size, room, kWhite); y += .028f; }
    for (int i = 0; i < (int)p.choices.size(); ++i, y += .028f) {
        const bool on = i == p.at;
        if (on) box(in - .004f, y - .013f, room, .026f, kWhite);
        line(say(kWords[p.choices[i]]), in + .004f, y, size, room - .08f, on ? kInk : kWhite, !on);
        if (on && keys.on_pad) { if (!keys.pad[touches::valider].empty()) key(keys.pad[touches::valider][0], in + room - .010f, y); }
        else if (on && !keys.of[touches::valider].empty()) { const std::string u = capitals(say(touches::shown(keys.of[touches::valider][0]).c_str())); text(u.c_str(), in + room - .012f, y - .0093f, .015f, 0x55565EFF, 2, false); }
    }
}
} // namespace prereglages
