// QuickMountWheel : la roue « Personnaliser ». Montre les emplacements de l'arme en main, et monte ou retire ce que le joueur possede.
// Ici : ce que la roue sait et decide. Le dessin et les touches sont dans roue.cpp, le montage dans montage.hpp.
//
// Table des emplacements (QuickMountWheel.txt, faite par table.py) :
//   ARME arme nom
//   E genre emplacement           genre : 0 lunette, 1 mires, 2 bouche, 3 poignee avant, 4 lampe, 5 chargeur
//                                 a partir de 6, les pieces de la deuxieme page, au coffre seulement (kKindName ; lignes faites par tools/workshop_parts.py)
//   P piece nom                   une piece de l'emplacement juste au-dessus ; seul son nom sert
// Les textes sont en anglais ici ; QuickMountWheel.<langue>.txt les traduit, une ligne « anglais = traduction » chacun. Sans
// traduction, l'anglais s'affiche.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>
#include "montage.hpp"
#include "regles.hpp"
#include "uniques.hpp"

namespace roue {
// Exception : sur la M306, la platine des micro-viseurs n'est pas le rail des grands. Hors du coffre et du marchand, un micro contre un micro,
// un grand contre un grand. Les autres armes suivent la regle commune (DevilFlippy, 27/12).
inline constexpr std::initializer_list<uint32_t> kApart = {0xACBF3E81};
constexpr bool micro(uint32_t part) { return part == 0xA7E9BD14 || part == 0x7650D9E3 || part == 0xC1B0D23E || part == 0xD30374E3; }
using montage::Ped;
constexpr int kKinds = 6, kFamilies = 18; // six places par page ; les genres 6 a 17 sont ceux de la deuxieme page
constexpr int kSeat[kKinds] = {0, 7, 1, 3, 2, 4}; // le chargeur en bas au centre : la gauche est a l'arme 3D
constexpr const char* kKindName[kFamilies] = {"Optic", "Iron Sights", "Muzzle", "Foregrip", "Light", "Magazine",
    "Barrel", "Stock", "Grip", "Handguard", "Forend", "Receiver", "Frame", "Slide", "Trigger", "Handle", "Furniture", "Engraving"};
// Deuxieme page : la place preferee de chaque genre (rang dans kSeat), la meme d'une arme a l'autre ; prise, la premiere libre de kSpare.
// Canon a droite de la bouche, crosse a gauche, poignee en bas, comme sur l'arme.
constexpr int kHome[kFamilies - kKinds] = {2, 1, 5, 4, 4, 0, 4, 0, 3, 0, 4, 0};
constexpr int kSpare[kKinds] = {4, 5, 3, 0, 1, 2};
// un fusil ne va pas sans chargeur ; sans mires il ne se vise plus : ces deux-la se changent, sans se retirer
constexpr bool kCanBare[kFamilies] = {true, false, true, true, true, false};

struct Place { int kind; uint32_t slot; std::vector<uint32_t> order = {}; }; // order : les pieces, dans l'ordre du jeu
struct Table {
    std::map<uint32_t, std::vector<Place>> places; // par arme
    std::map<uint32_t, std::string> names;         // armes et pieces
    std::map<std::string, std::string> words;      // la langue
    int speak(FILE* f) {
        words.clear();
        char line[1200];
        while (fgets(line, sizeof line, f)) {
            std::string s = line;
            if (s.compare(0, 3, "\xEF\xBB\xBF") == 0) s.erase(0, 3); // fichier enregistre par le Bloc-notes
            while (!s.empty() && (unsigned char)s.back() <= ' ') s.pop_back();
            const size_t at = s.find(" = ");
            if (s.empty() || s[0] == '#' || at == std::string::npos || at + 3 >= s.size()) continue;
            words[s.substr(0, at)] = s.substr(at + 3);
        }
        return (int)words.size();
    }
    std::string say(const std::string& english) const { const auto it = words.find(english); return it == words.end() ? english : it->second; }
    bool load(FILE* f) {
        char line[300], name[200];
        uint32_t weapon = 0, a = 0;
        int kind = 0;
        while (fgets(line, sizeof line, f)) {
            name[0] = 0;
            if (sscanf(line, "ARME %x %199[^\r\n]", &a, name) >= 1) { weapon = a; places[a]; if (name[0]) names[a] = name; }
            else if (weapon && sscanf(line, "E %d %x", &kind, &a) == 2 && kind >= 0 && kind < kFamilies) places[weapon].push_back({kind, a});
            else if (sscanf(line, "P %x %199[^\r\n]", &a, name) == 2) { names[a] = name; if (weapon && !places[weapon].empty() && a >> 16 != 0x4C55) places[weapon].back().order.push_back(a); }
        }
        return !places.empty();
    }
    bool true_sights = false; // l'option de noms du mod de viseurs
    std::string name(uint32_t item) const {
        const auto it = names.find(item);
        if (it != names.end()) {
            const size_t inch = it->second.find("\" "); // « 10.5" Short » : seul le mot se traduit
            if (inch != std::string::npos && !words.count(it->second)) return it->second.substr(0, inch + 2) + say(it->second.substr(inch + 2));
            return say(it->second); }
        char t[24]; snprintf(t, sizeof t, " %08X", item);
        return say("Part") + t;
    }
};

struct Spot {
    int kind = 0;
    int home = -1;                   // deuxieme page : sa place sur la roue (rang dans kSeat)
    int page() const { return kind >= kKinds; }
    int cell() const { return home < 0 ? kind : home; }
    uint32_t slot = 0, on = 0;       // on : la piece montee, 0 aucune
    std::vector<uint32_t> choices;   // les pieces possedees, puis 0 (retirer) quand c'est permis
    size_t pick = 0;                 // ce que le clic ferait
    uint32_t kept = 0;               // la page : la piece retenue, montee a la fermeture de la roue
    bool nothing() const { return !on && choices.empty(); } // rien achete : icone d'absence
    bool offer() const { return pick < choices.size() && choices[pick] != on; }
    void want(uint32_t part) { for (size_t i = 0; i < choices.size(); ++i) if (choices[i] == part) pick = i; }
    void turn(int by) {
        const int n = (int)choices.size();
        if (n) pick = (size_t)((((int)pick + by) % n + n) % n);
    }
};

struct Wheel {
    const Table* table = nullptr;
    bool open = false;
    uint32_t weapon = 0;
    montage::Guid gun;                 // l'exemplaire montre
    montage::Guid last; uint32_t last_weapon = 0; // la derniere arme vue en main
    const char* how = "";              // comment l'arme a ete trouvee
    std::vector<Spot> spots;
    int hover = -1;
    uint32_t worn = 0;                 // le dernier silencieux range
    montage::Job job;
    std::string message;
    std::vector<uint32_t> shop;        // armes dont le viseur demande un adaptateur pose par l'armurier
    std::vector<montage::Record> bought_; // et ce qui est range avec lui
    std::vector<montage::Record> parts_; // tout ce que porte l'exemplaire montre

    bool unique = false;               // arme unique : ses pieces ne se changent pas
    bool workshop = false;             // seulement dans la page Personnaliser de l’inventaire du coffre
    int page = 0;                      // la page montree : 0 les accessoires, 1 les pieces de l'arme
    bool all_parts = false;            // [Customize] TrunkParts : la deuxieme page existe, au coffre
    bool full() const { return workshop && all_parts; }
    bool can_remove = false;           // [Options] RetraitViseur : le viseur d'une arme d'armurier peut s'enlever
    bool everything = false;           // [Options] ToutesLesPieces : toutes celles du marchand, possedees ou non ; montees, elles sont donnees

    bool busy() const { return !job.over(); }
    // Cycle in screen order. A skipped slot must never receive a pending change.
    bool cycle_slot(int direction) {
        if (!direction || busy() || spots.empty()) return false;
        const bool current = hover >= 0 && hover < (int)spots.size();
        const int start = current ? kSeat[spots[hover].cell()] : direction > 0 ? 7 : 0;
        int next_slot = -1, best = 8;
        for (int i = 0; i < (int)spots.size(); ++i) {
            if (i == hover || spots[i].nothing() || spots[i].page() != page) continue;
            const int distance = ((kSeat[spots[i].cell()] - start) * direction + 8) % 8;
            if (distance < best) best = distance, next_slot = i;
        }
        if (next_slot < 0) return false;
        if (current) spots[hover].want(spots[hover].kept);
        hover = next_slot;
        return true;
    }
    bool has_page(int which) const { return std::any_of(spots.begin(), spots.end(), [&](const Spot& s) { return s.page() == which && !s.nothing(); }); }
    // une arme qui n'a que des pieces de la deuxieme page ne s'ouvre qu'au coffre
    bool usable(uint32_t w, bool trunk) const {
        const auto it = table->places.find(w);
        return it != table->places.end() && std::any_of(it->second.begin(), it->second.end(), [&](const Place& p) { return p.kind < kKinds || trunk; });
    }
    bool known(uint32_t w) const { const auto it = table->places.find(w); return it != table->places.end() && !it->second.empty(); }
    // une fois par seconde, roue fermee : retient l'arme en main, car elle peut etre rangee quand la roue du jeu s'ouvre
    void remember(Ped p) {
        montage::Record r;
        if (montage::in_hand(p, r)) last = r.guid(), last_weapon = r.item();
    }
    // l'arme en main ; sinon celle que le jeu dit choisie, celle qu'on a vue en main, puis une arme portee
    bool find(Ped p, montage::Record& r) {
        how = "en main";
        if (montage::in_hand(p, r)) return true;
        std::vector<montage::Record> all;
        montage::on_body(p, all, true);
        const uint32_t chosen = (uint32_t)montage::invoke_native(montage::kHeld, p);
        how = "choisie";
        for (const auto& x : all) if (x.item() == chosen && known(chosen)) { r = x; return true; }
        how = "vue en main avant";
        if (last_weapon && (chosen == last_weapon || !known(chosen)) && montage::read(montage::inventory(p), last, r) && r.item() == last_weapon) return true;
        how = "portee";
        for (const auto& x : all) if (known(x.item())) { r = x; return true; }
        how = "introuvable";
        return false;
    }
    // false : pas d'arme, ou arme sans emplacement
    bool show(Ped p) {
        open = false; hover = -1; message.clear(); weapon = 0;
        montage::Record r;
        if (!table || !find(p, r)) return false;
        return show(p, r);
    }
    bool show(Ped p, const montage::Record& r) { // cette arme-la
        open = false; hover = -1; message.clear();
        weapon = r.item();
        if (!known(weapon)) return false;
        fill(p, r.guid());
        return open = !spots.empty();
    }
    void close() { open = workshop = false; hover = -1; }
    // x, y : ecart au centre, en hauteurs d'ecran ; au centre, rien n'est vise
    void aim(float x, float y, float inner) {
        const float d = std::sqrt(x * x + y * y);
        const int n = (int)spots.size();
        if (!n || d < inner) return; // pres du centre : on garde l'emplacement choisi
        constexpr float turn = 6.2831853f;
        float a = std::atan2(x, -y) + turn / (2 * n); // 0 en haut, sens des aiguilles
        if (a < 0) a += turn;
        hover = (int)(a / turn * n) % n;
    }
    void next(int by) { if (const int n = (int)spots.size(); n && !busy()) hover = hover < 0 ? 0 : ((hover + by) % n + n) % n, message.clear(); }
    // le silencieux d'un geste : range celui qui est monte, sinon remet le dernier porte ou le premier possede
    bool is_suppressor(uint32_t item) const { const auto it = table->names.find(item); return it != table->names.end() && it->second.find("Suppressor") != std::string::npos; }
    int muzzle() const { for (size_t i = 0; i < spots.size(); ++i) if (spots[i].kind == 2) return (int)i; return -1; }
    bool suppressed() const { const int i = muzzle(); return i >= 0 && is_suppressor(spots[i].on); }
    uint32_t suppressor() const {
        const int i = muzzle();
        uint32_t found = 0;
        if (i >= 0) for (const uint32_t c : spots[i].choices) if (is_suppressor(c) && (!found || c == worn)) found = c;
        return found;
    }
    bool silence(Ped p) {
        const int i = muzzle();
        if (busy() || i < 0) return false;
        const bool off = suppressed();
        const uint32_t want = off ? 0 : suppressor();
        if (off) worn = spots[i].on; else if (!want) return false;
        for (size_t k = 0; k < spots[i].choices.size(); ++k) if (spots[i].choices[k] == want) { spots[i].pick = k; hover = i; return click(p); }
        return false;
    }
    void scroll(int by) { if (!busy() && hover >= 0) spots[hover].turn(by); }
    // monte, change ou retire ; false quand il n'y a rien a faire
    bool click(Ped p) {
        if (busy() || hover < 0 || !spots[hover].offer()) return false;
        const Spot& s = spots[hover];
        message.clear();
        montage::Record r;
        const bool held = montage::in_hand(p, r) && r.guid() == gun;
        job.only_bought = !everything;
        job.start(s.slot, s.choices[s.pick], held ? nullptr : &gun);
        return true;
    }
    // une fois par image, roue ouverte ou non : un montage commence va toujours au bout
    void step(Ped p, uint64_t now) {
        if (!busy()) return;
        job.step(p, now);
        if (busy()) return;
        if (job.state == montage::Job::failed) message = table->say("Cannot be fitted");
        montage::Record r;
        if (!open) return;
        if (montage::in_hand(p, r) && r.item() == weapon) fill(p, r.guid()); // le jeu a pu sortir un autre exemplaire
        else if (montage::read(montage::inventory(p), gun, r)) fill(p, gun);
        else close();
    }

    // cette piece ne va pas avec ce qui est monte (garde-main, canon...), d'apres le catalogue du jeu
    template <class All> static bool refused(uint32_t w, uint32_t part, const All& all) {
        for (const regles::Clash& k : regles::kAll) if (k.gun == w && k.part == part)
            for (const auto& r : all) if (r.fitted() && r.item() == k.base) return true;
        return false;
    }

    // arme de la liste, sans piece a rail : le premier viseur se monte et le dernier se retire chez l'armurier (DevilFlippy, 27/12)
    template <class All> bool needs_shop(const All& all) const {
        if (workshop || std::find(shop.begin(), shop.end(), weapon) == shop.end()) return false;
        for (const regles::Mount& m : regles::kMounts) if (m.gun == weapon && m.rail)
            for (const auto& r : all) if (r.fitted() && r.item() == m.rail) return false;
        return true;
    }

    // Au coffre, une piece qui demande un autre garde-main l'amene avec elle : seulement un garde-main achete pour cette arme (DevilFlippy, 27/12)
    struct Swap { uint32_t slot, was, part; montage::Guid old; };
    static bool clashes(uint32_t w, uint32_t part, uint32_t base) { for (const regles::Clash& k : regles::kAll) if (k.gun == w && k.part == part && k.base == base) return true; return false; }
    // le garde-main a mettre a la place de « r » pour porter ces pieces ; 0 : aucun, ou celui en place convient
    uint32_t other_base(const montage::Record& r, const std::vector<uint32_t>& carried) const {
        const auto good = [&](uint32_t base) { return std::none_of(carried.begin(), carried.end(), [&](uint32_t c) { return clashes(weapon, c, base); }); };
        if (good(r.item())) return 0;
        for (const montage::Record& b : bought_) if (b.slot() == r.slot() && b.item() != r.item() && good(b.item())) return b.item();
        return 0;
    }
    template <class F> std::vector<Swap> swaps(F part_of) const { // part_of : la piece voulue dans chaque emplacement
        std::vector<Swap> out;
        if (!workshop || unique || all_parts) return out; // avec la deuxieme page, le garde-main est une case comme les autres
        std::vector<uint32_t> carried;
        for (const Spot& s : spots) if (const uint32_t c = part_of(s)) carried.push_back(c);
        for (const montage::Record& r : parts_) if (r.fitted()) if (const uint32_t b = other_base(r, carried)) out.push_back({r.slot(), r.item(), b, r.guid()});
        return out;
    }
    bool can_carry(uint32_t part) const { // le garde-main monte va, ou un autre est achete
        for (const montage::Record& r : parts_) if (r.fitted() && clashes(weapon, part, r.item()) && !(workshop && other_base(r, {part}))) return false;
        return true;
    }
    // ---- la deuxieme page : toutes les pieces sont des cases, et un choix peut en entrainer d'autres
    // ces deux pieces ne vont pas ensemble ; 0 : l'emplacement est vide
    bool conflict(uint32_t slot_a, uint32_t a, uint32_t slot_b, uint32_t b) const {
        if (a && b && (clashes(weapon, a, b) || clashes(weapon, b, a))) return true;
        for (const regles::Pair& r : regles::kPairs) if (r.gun == weapon)
            if ((a && r.part == a && r.slot == slot_b && r.other == b) || (b && r.part == b && r.slot == slot_a && r.other == a)) return true;
        return false;
    }
    struct Change { int spot; uint32_t part; };
    struct Forced { int by, spot; uint32_t was, now; }; // « by » a entraine ce changement : rendu s'il change encore
    std::vector<Forced> forced_;
    // Ce que le choix de « part » dans la case « first » change ailleurs. Une piece de la deuxieme page, ou une piece qui ne se retire pas, est
    // remplacee par une autre du joueur ; un accessoire est retire. Faux : rien de possede ne convient, « blame » est la piece qui gene.
    bool resolve(int first, uint32_t part, std::vector<Change>& out, uint32_t& blame) const {
        out.clear(); blame = 0;
        if (!full()) return true;
        std::vector<Change> fixed{{first, part}};
        std::vector<uint32_t> start; // d'abord, ce que le choix precedent de cette meme case avait entraine est rendu
        for (const Spot& s : spots) start.push_back(s.kept);
        for (const Forced& f : forced_) if (f.by == first && spots[f.spot].kept == f.now) start[f.spot] = f.was;
        const auto now = [&](int i) { for (const Change& c : fixed) if (c.spot == i) return c.part; return start[i]; };
        const auto against = [&](int i, uint32_t x) { // la piece deja decidee qui refuse x dans la case i, ou -1
            for (const Change& c : fixed) if (c.spot != i && conflict(spots[i].slot, x, spots[c.spot].slot, c.part)) return c.spot;
            return -1;
        };
        for (bool again = true; again;) {
            again = false;
            for (const int turn : {1, 0}) for (int i = 0; i < (int)spots.size(); ++i) { // les pieces de l'arme d'abord, puis ce qu'elles portent
                const Spot& s = spots[i];
                if (s.page() != turn || against(i, now(i)) < 0) continue;
                if (std::any_of(fixed.begin(), fixed.end(), [&](const Change& c) { return c.spot == i; })) { blame = now(i) ? now(i) : now(against(i, 0)); return false; }
                const bool bare = std::find(s.choices.begin(), s.choices.end(), 0u) != s.choices.end();
                int least = 99; uint32_t best = 0; bool found = false;
                for (const uint32_t c : s.choices) { // celle qui derange le moins le reste ; a egalite, l'ordre du marchand
                    if (c == start[i] || against(i, c) >= 0 || (!c && !bare) || (c && bare && !turn && start[i])) continue; // un accessoire ne s'ajoute que s'il est exige
                    int trouble = !c ? 50 : 0;
                    for (int k = 0; k < (int)spots.size(); ++k) if (k != i) trouble += conflict(s.slot, c, spots[k].slot, now(k));
                    if (trouble < least) least = trouble, best = c, found = true;
                }
                if (!found) { blame = start[i] ? start[i] : part; return false; }
                fixed.push_back({i, best}); again = true;
            }
        }
        for (int i = 0; i < (int)spots.size(); ++i) if (i != first && now(i) != spots[i].kept) out.push_back({i, now(i)});
        return true;
    }
    // Le choix de la page : la piece, et tout ce qu'elle entraine. Faux : impossible, rien n'a change.
    bool choose(int i, uint32_t part, std::vector<Change>& more, uint32_t& blame) {
        if (!resolve(i, part, more, blame)) return false;
        std::vector<Forced> after;
        for (const Forced& f : forced_) if (f.by == i && spots[f.spot].kept == f.now) after.push_back(f);
        std::erase_if(forced_, [&](const Forced& f) { return f.by == i; });
        for (const Change& c : more) {
            const auto before = std::find_if(after.begin(), after.end(), [&](const Forced& f) { return f.spot == c.spot; });
            const uint32_t was = before == after.end() ? spots[c.spot].kept : before->was;
            if (before != after.end()) after.erase(before);
            if (c.part != was) forced_.push_back({i, c.spot, was, c.part});
            take(c.spot, c.part);
        }
        for (const Forced& f : after) forced_.push_back(f); // entraine par l'ancien choix, et encore vrai avec le nouveau
        take(i, part);
        return true;
    }
    void take(int i, uint32_t part) { spots[i].kept = part; spots[i].want(part); }
    // Apres un prereglage dont il manque des pieces : ce qui ne tient plus avec le reste est regle comme un choix, ou rendu
    void mend() {
        forced_.clear();
        if (!full()) return;
        for (const int turn : {1, 0}) for (int i = 0; i < (int)spots.size(); ++i) {
            if (spots[i].page() != turn || spots[i].kept == spots[i].on) continue;
            std::vector<Change> more; uint32_t blame;
            if (!resolve(i, spots[i].kept, more, blame)) { take(i, spots[i].on); continue; }
            for (const Change& c : more) take(c.spot, c.part);
        }
    }
    // L'ordre de montage : ce qui part, puis les pieces de l'arme (celle qui en porte une autre d'abord, suivie de ce qu'elle portait et garde), puis le reste.
    std::vector<int> order_of_changes() const {
        std::vector<int> out;
        const auto record = [&](int i) -> const montage::Record* { for (const montage::Record& r : parts_) if (r.fitted() && r.slot() == spots[i].slot) return &r; return nullptr; };
        const auto owner = [&](int i) { // la case qui porte la piece de celle-ci, ou -1
            if (const montage::Record* r = record(i)) for (int k = 0; k < (int)spots.size(); ++k) if (k != i) if (const montage::Record* o = record(k); o && r->parent() == o->guid()) return k;
            return -1;
        };
        const auto depth = [&](int i) { int n = 0; for (int k = owner(i); k >= 0 && n < 6; k = owner(k)) ++n; return n; };
        const auto changed = [&](int i) { return spots[i].kept != spots[i].on; };
        const int n = (int)spots.size();
        for (int i = 0; i < n; ++i) if (changed(i) && !spots[i].kept) out.push_back(i);
        std::vector<int> again; // remontees parce que leur support change
        for (int level = 0; level < 7; ++level) for (int i = 0; i < n; ++i) {
            if (depth(i) != level || !spots[i].kept) continue;
            const int o = owner(i);
            const bool lost = o >= 0 && ((changed(o) && spots[o].kept) || std::find(again.begin(), again.end(), o) != again.end());
            if (changed(i) ? spots[i].page() : lost) out.push_back(i);
            if (!changed(i) && lost) again.push_back(i);
        }
        for (int i = 0; i < n; ++i) if (changed(i) && spots[i].kept && !spots[i].page()) out.push_back(i);
        return out;
    }
    // La piece que porte une case de la deuxieme page, meme sur le terrain ou ces cases n'existent pas ; 0 : inconnue
    uint32_t fitted_in(uint32_t slot) const { for (const montage::Record& r : parts_) if (r.fitted() && r.slot() == slot) return r.item(); return 0; }
    // les emplacements de la deuxieme page quand elle n'est pas ouverte, pour les prereglages
    std::vector<Place> far_slots() const {
        std::vector<Place> out;
        if (!all_parts || full() || !table) return out;
        if (const auto it = table->places.find(weapon); it != table->places.end()) for (const Place& p : it->second) if (p.kind >= kKinds) out.push_back({p.kind, p.slot});
        return out;
    }
    // Les cases de la deuxieme page sur la roue : d'abord leur place a elles, puis une place libre
    void seat_second() {
        bool used[kKinds] = {};
        for (const bool first : {true, false}) for (Spot& s : spots) if (s.page() && s.home < 0) {
            const int want = kHome[s.kind - kKinds];
            if (first && !used[want]) used[s.home = want] = true;
            else if (!first) for (const int c : kSpare) if (!used[c]) { used[s.home = c] = true; break; }
        }
        std::erase_if(spots, [](const Spot& s) { return s.page() && s.home < 0; }); // six places : jamais plus dans la table, controle par les tests
    }
    // « first » vient d'etre choisi : ce qui ne tient avec lui sur aucun garde-main achete est retire
    void agree(const Spot& first) {
        if (!workshop || all_parts) return;
        std::vector<uint32_t> carried; if (first.kept) carried.push_back(first.kept);
        for (Spot& s : spots) {
            if (&s == &first || !s.kept) continue;
            carried.push_back(s.kept);
            const bool ok = std::all_of(parts_.begin(), parts_.end(), [&](const montage::Record& r) {
                return !r.fitted() || std::none_of(carried.begin(), carried.end(), [&](uint32_t c) { return clashes(weapon, c, r.item()); }) || other_base(r, carried); });
            if (ok) continue;
            carried.pop_back();
            if (std::find(s.choices.begin(), s.choices.end(), 0u) != s.choices.end()) s.kept = 0, s.want(0);
        }
    }

    enum Why { absent, clash, adapter, concealed, trunk }; // pourquoi une piece n'est pas proposee ; concealed : l'arme cachee depasserait ; trunk : au coffre seulement
    Why why(const Spot& s, uint32_t part, uint32_t& base) const {
        if (!everything && std::none_of(bought_.begin(), bought_.end(), [&](const montage::Record& r) { return r.slot() == s.slot && r.item() == part; })) return absent;
        for (const regles::Clash& k : regles::kAll) if (k.gun == weapon && k.part == part)
            for (const auto& r : parts_) if (r.fitted() && r.item() == k.base) { base = k.base; return clash; }
        if (full()) return clash; // achetee, mais rien de possede ne la porte
        return s.kind == 0 && needs_shop(parts_) ? adapter : absent;
    }

    // combien le joueur en a en tout, toutes armes confondues : pour le journal seulement
    static int count(Ped p, uint32_t item) {
        return (int)montage::invoke_native(0x0368842118780FA2, montage::inventory(p), item, 0);
    }

private:
    void fill(Ped p, montage::Guid the_gun) {
        gun = the_gun;
        const auto all = parts_ = montage::parts(montage::inventory(p), gun);
        bought_ = montage::parts(montage::inventory(p), gun, true);
        unique = std::any_of(all.begin(), all.end(), [](const montage::Record& r) { return r.fitted() && uniques::has(r.item()); });
        spots.clear(); forced_.clear();
        for (const Place& place : table->places.at(weapon)) {
            if (place.kind >= kKinds && !full()) continue;
            Spot s;
            s.kind = place.kind; s.slot = place.slot;
            for (const montage::Record& r : all) if (r.slot() == s.slot && r.fitted()) s.on = r.item();
            for (const montage::Record& r : bought_) { // achetee pour cet exemplaire, montee ou rangee ; la meme piece sur une autre arme ne compte pas
                if (r.slot() != s.slot) continue;
                if (std::find(s.choices.begin(), s.choices.end(), r.item()) == s.choices.end()) s.choices.push_back(r.item());
            }
            if (everything) for (const uint32_t item : place.order)
                if (std::find(s.choices.begin(), s.choices.end(), item) == s.choices.end()) s.choices.push_back(item);
            // refusee par le garde-main, le canon... monte : absente de la case, qui se verrouille s'il ne reste rien
            if (!full()) std::erase_if(s.choices, [&](uint32_t c) { return c != s.on && !can_carry(c); });
            const bool stays = s.kind == 0 && needs_shop(all); // un viseur monte se change, sans se retirer
            if (stays && !s.on) s.choices.clear();
            if (stays && std::find(kApart.begin(), kApart.end(), weapon) != kApart.end())
                std::erase_if(s.choices, [&](uint32_t c) { return micro(c) != micro(s.on); });
            const auto rank = [&](uint32_t c) { return std::find(place.order.begin(), place.order.end(), c) - place.order.begin(); };
            std::stable_sort(s.choices.begin(), s.choices.end(), [&](uint32_t a, uint32_t b) { return rank(a) < rank(b); });
            // P90 : la poignee d'origine fait partie de l'avant de l'arme, elle se remplace mais ne se retire pas
            const bool part_of_gun = s.kind == 3 && std::any_of(place.order.begin(), place.order.end(), [&](uint32_t c) { const auto it = table->names.find(c); return it != table->names.end() && it->second == "Standard"; });
            // Une poignee pistolet separee ne va qu'avec certaines crosses : elle seule peut manquer. Une piece d'usine que l'inventaire ne nomme pas se retrouve aussi en vidant la case.
            const bool can_be_empty = s.page() && (!s.on || std::any_of(std::begin(regles::kPairs), std::end(regles::kPairs), [&](const regles::Pair& r) { return r.gun == weapon && r.slot == s.slot && !r.other; }));
            if (can_be_empty && !s.choices.empty()) s.choices.push_back(0);
            if (kCanBare[s.kind] && !part_of_gun && (!stays || can_remove) && !s.choices.empty()) s.choices.push_back(0);
            if (unique) s.choices.clear();
            s.kept = s.on;
            for (size_t i = 0; i < s.choices.size(); ++i) if (s.choices[i] == s.on) s.pick = i;
            if (s.choices.size() > 1) s.turn(1); // le clic propose tout de suite un changement
            spots.push_back(s);
        }
        std::stable_sort(spots.begin(), spots.end(), [](const Spot& a, const Spot& b) { return a.kind < b.kind; });
        if (!full()) return;
        seat_second();
        std::vector<Change> more; uint32_t blame;
        std::vector<std::vector<uint32_t>> good;
        for (int i = 0; i < (int)spots.size(); ++i) { // ce qu'aucune piece possedee ne permet n'est pas propose
            auto list = spots[i].choices;
            std::erase_if(list, [&](uint32_t c) { return c != spots[i].on && !resolve(i, c, more, blame); });
            good.push_back(std::move(list));
        }
        for (int i = 0; i < (int)spots.size(); ++i) {
            Spot& s = spots[i]; s.choices = std::move(good[i]); s.pick = 0; s.want(s.on);
            if (s.choices.size() > 1) s.turn(1);
        }
    }
};
} // namespace roue
