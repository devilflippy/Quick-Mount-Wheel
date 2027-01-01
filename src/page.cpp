// SPDX-FileCopyrightText: 2026 DevilFlippy
// SPDX-License-Identifier: GPL-3.0-only
#include "cadence.hpp"
#include "cursor_position.hpp"
// QuickMountWheel : essai de la page « Personnaliser » dans la vraie roue du jeu (page.hpp). Le jeu garde son mode Personnaliser : camera, temps,
// retour (Ctrl), silencieux (R) et lampe restent les siens. Ici : les cartes deviennent les emplacements de l'arme, la souris choisit la
// carte, A et E la piece. Rien n'est monte avant la fermeture de la roue : tous les choix partent alors ensemble. Rien n'est lu dans le coffre.
#include <windows.h>
#include "hote.hpp"
#include "modfiles.hpp"
#include <cstdarg>
#include "roue.hpp"
#include "sony.hpp"
#include "wheel_controller.hpp"
#include "touches.hpp"
#include "options_roue.hpp"
#include "memoire.hpp"
#include "page.hpp"
#include "dessin.hpp"
#include "prereglages.hpp"
#include "menu_rows.hpp"
#include "tenue.hpp"
#include "arme3d.hpp"
#include "effets.hpp"
#include "jauges.hpp"
#include "slot_icons.hpp"
#include "langue.hpp"
#include "dissimulation.hpp"

namespace {
struct VhMouse { uint32_t size; float x, y; BOOL inside; uint32_t buttons; int32_t wheel; };
void (*g_wait)(DWORD);
void (*g_init)(uint64_t);
void (*g_push)(uint64_t);
uint64_t* (*g_call)();
BOOL (*g_mouse)(VhMouse*);
BOOL (*g_label)(uint32_t, const char*);

int (*g_read_label)(uint32_t, char*, int);
void (*g_block_input)(uint32_t);
manette::ControllerInput<WheelSonyReader<>> g_controller;
const manette::Pad& g_pad = g_controller.state.pad;
void (*g_block)(int); // garde une touche hors du jeu pendant une image ; absente d'un ViceHook trop ancien
touches::Keys g_keys;
char g_ini[MAX_PATH + 8] = "";
FILE* g_log = nullptr;
roue::Table g_table;
roue::Wheel g_wheel;

montage::GameImage g_image;
constexpr bool g_detail = false;
bool useful(const char* t) {
    for (const char* k : {"START", "ViceHook", "version", "table", "PRET", "LANGUE", "ICONES", "MANETTE", "MEMOIRE", "REFUS", "DIRECT", "PREREGLAGE", "COFFRE",
        "ROUE DISPARUE", "PAGE", "COUT", "MONTAGE", "RETENU"}) if (!strncmp(t, k, strlen(k))) return true;
    return false;
}
void say(const char* text, ...) {
    if (!g_log || (!g_detail && !useful(text))) return;
    SYSTEMTIME t; GetLocalTime(&t);
    fprintf(g_log, "%02u:%02u:%02u.%03u ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    va_list a; va_start(a, text); vfprintf(g_log, text, a); va_end(a);
    fputc('\n', g_log); fflush(g_log);
}
bool native(uint64_t id, const uint64_t* args, int n, uint64_t out[2]) {
    g_init(id);
    for (int i = 0; i < n; ++i) g_push(args[i]);
    const uint64_t* r = g_call();
    if (r) out[0] = r[0], out[1] = r[1];
    return r != nullptr;
}
constexpr uint64_t kPlayerPed = 0x6471F11FF69D8A77;

montage::Ped me() {
    g_init(kPlayerPed);
    const uint64_t* p = g_call();
    return p ? montage::Ped{p[0], p[1]} : montage::Ped{};
}

uint64_t g_items_at = 0; bool g_items_pad = false, g_items_new = false;
bool front(HWND& window) {
    window = GetForegroundWindow();
    DWORD pid = 0;
    GetWindowThreadProcessId(window, &pid);
    return pid == GetCurrentProcessId();
}
bool down(int vk) { return GetAsyncKeyState(vk) & 0x8000; }

// Notre pointeur. La couche clavier-souris de Vodka cache le curseur et le tient au centre : sa place ne dit alors rien. Les
// deplacements demandes a Windows sont donc additionnes ici, par un guet pose seulement pendant que la roue est ouverte.
volatile LONG g_watch = 0, g_dx = 0, g_dy = 0;
struct FirstMove { POINT hook, physical, seen; }; // for the log: the first movement of the session, read all three ways
FirstMove g_first{};
volatile LONG g_first_state = 0; // 0 nothing yet, 1 ready to log, 2 logged
LRESULT CALLBACK on_mouse(int code, WPARAM what, LPARAM l) {
    if (code == HC_ACTION && what == WM_MOUSEMOVE) {
        POINT now;
        const auto* m = (const MSLLHOOKSTRUCT*)l;
        if (qmw::physicalCursor(now)) {
            InterlockedAdd(&g_dx, m->pt.x - now.x); InterlockedAdd(&g_dy, m->pt.y - now.y);
            if (!g_first_state) { g_first = {m->pt, now, now}; GetCursorPos(&g_first.seen); InterlockedExchange(&g_first_state, 1); }
        }
        HWND w; if (tenue::aim_ours() && tenue::cursor_held() && front(w)) return 1; // comptee pour nous, jamais donnee au jeu
    }
    if (code == HC_ACTION && (what == WM_MOUSEWHEEL || what == WM_MOUSEHWHEEL) && tenue::wheel_ours()) { // comptee ici, jamais donnee au jeu
        HWND w;
        if (front(w)) { if (what == WM_MOUSEWHEEL) InterlockedAdd(&tenue::g_wheel_turn, (short)HIWORD(((const MSLLHOOKSTRUCT*)l)->mouseData)); return 1; }
    }
    return CallNextHookEx(nullptr, code, what, l);
}
DWORD WINAPI watch(void*) {
    HHOOK hook = nullptr;
    for (;; MsgWaitForMultipleObjects(0, nullptr, FALSE, g_watch ? 10 : 50, QS_ALLINPUT)) {
        if (g_watch && !hook) hook = SetWindowsHookExW(WH_MOUSE_LL, on_mouse, GetModuleHandleW(nullptr), 0);
        if (!g_watch && hook) { UnhookWindowsHookEx(hook); hook = nullptr; }
        MSG m;
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
    }
}

// Une touche gardee hors du jeu l'est aussi pour GetAsyncKeyState (ViceHook le detourne) : elle est alors lue dans les messages de la fenetre.
volatile LONG g_pressed[256] = {}, g_heard = 0;
volatile LONG g_keyed = 0; // le clavier vient de servir
volatile LONG g_typed = 0; // une touche vient de bouger
struct Letter { DWORD key; BYTE scan; bool shift; };
volatile LONG g_listen = 0; // un nom de prereglage est en train d'etre ecrit
Letter g_letters[32]; LONG g_letter_in = 0, g_letter_out = 0; // le jeu de touches et la page tournent sur le meme fil
void on_key(DWORD key, WORD, BYTE scan, BOOL, BOOL, BOOL, BOOL up) {
    if (manette::is((int)key)) return; // les boutons sont lus par g_pad
    InterlockedExchange(&g_typed, 1); InterlockedExchange(&g_keyed, 1);
    if (g_listen && !up && g_letter_in - g_letter_out < 32) g_letters[g_letter_in++ & 31] = {key, scan, g_pressed[VK_SHIFT] || g_pressed[VK_LSHIFT] || g_pressed[VK_RSHIFT]};
    if (key < 256) InterlockedExchange(&g_pressed[key], !up); InterlockedExchange(&g_heard, 1); }
bool keep_from_game(int action) { // rend vrai si la touche est tenue ; sans messages recus, rien n'est garde
    bool held = false;
    for (const int vk : g_keys.of[action]) if (vk > 6 && vk < 0x100) { if (g_block && g_heard) g_block(vk), held |= g_pressed[vk] != 0; }
    return held;
}
tenue::Keeper g_keeper;
bool pad_holds_wheel() {
    for (const int button : g_keys.pad[touches::tenir]) if (g_pad.down(button)) return true;
    return false;
}
void read_pad() {
    auto& state = g_controller.state;
    const int previous = state.source;
    g_controller.poll(pad_holds_wheel());
    const bool keyed = InterlockedExchange(&g_keyed, 0) != 0;
    const bool switched = previous != state.source;
    const bool held = pad_holds_wheel();
    if (g_pad.moved || (switched && (held || g_pad.held || g_pad.x || g_pad.y))) g_keys.on_pad = true;
    else if (keyed || !g_pad.there || switched) g_keys.on_pad = false;
    if (g_keys.on_pad) dessin::g_playstation = state.playstation;
    if (held) {
        const int route = state.source == 0 ? 0 : g_controller.sony.viaVodka ? 1 : 2;
        static int lastRoute = -1;
        if (lastRoute != route) {
            lastRoute = route;
            say("MANETTE roue : %s", route == 0 ? "ViceHook" : route == 1 ? "Vodka" : "PlayStation HID");
        }
    }
}
void let_go() { g_keeper.keep = false; tenue::drop(); tenue::give_wheel(); tenue::give_aim(); }
bool any(int action) {
    if (action == touches::tenir && tenue::on()) return true; for (const int vk : g_keys.of[action]) if (vk < 0x100 && down(vk)) return true; for (const int b : g_keys.pad[action]) if (g_pad.down(b)) return true; return false; }
bool has(int action, int vk) { for (const int k : g_keys.of[action]) if (k == vk) return true; return false; }
HKL layout() { return GetKeyboardLayout(GetWindowThreadProcessId(GetForegroundWindow(), nullptr)); }


// place de chaque genre sur la roue : 0 en haut, puis dans le sens des aiguilles
using roue::kSeat;
// deux textes du jeu empruntes (des noms de courses), rendus au retour : l'un puis l'autre, pour que l'ecran relise
constexpr uint32_t kBlank = 0x4D136C41;
// le jeu n'a qu'une icone de visee, celle de la lunette ; celle des mires est dessinee par nous
page::View g_view;
page::Card g_normal[8], g_last[8]; // la roue avant Personnaliser ; ce qui est ecrit
bool g_have = false, g_on = false;
int g_focus = 0;
uint32_t g_category = 0;
std::map<uint32_t, montage::Guid> g_seen; // les armes vues en main

void tell(uint64_t address) { const uint64_t a[2] = {page::kRoot, address}; uint64_t out[2]; native(page::kNotify, a, 2, out); }
void redraw(uint64_t card) { const uint64_t a[2] = {page::kRoot, card}; uint64_t out[2]; native(page::kObject, a, 2, out); }
arme3d::Preview g_gun3d;
// releve des notes : le panneau tel que le jeu l'a rempli, puis les effets de l'arme, des pieces portees et de chaque choix ; une fois par arme
void tell_effects(const std::vector<montage::Record>& all) {
    for (const auto& m : effets::panel(g_view.root)) say("NOTE %08X %s : %.3f sur %.1f, jauge %.4f", m.label, g_table.name(m.label).c_str(), m.value, m.high, m.shown);
    static std::vector<uint32_t> done;
    const auto one = [](const char* what, uint32_t item) {
        for (const auto& e : effets::of(item)) { float f; memcpy(&f, &e.w[3], 4); say("EFFET %s %08X %s : %08X %08X %08X %.4f %08X %08X %08X", what, item, g_table.name(item).c_str(), e.w[0], e.w[1], e.w[2], f, e.w[4], e.w[5], e.w[6]); }
    };
    std::string on;
    for (const auto& r : all) if (r.fitted()) { char t[24]; snprintf(t, sizeof t, " %08X", r.item()); on += t; }
    say("PORTE %08X :%s", g_wheel.weapon, on.c_str());
    if (std::find(done.begin(), done.end(), g_wheel.weapon) != done.end()) return;
    done.push_back(g_wheel.weapon);
    one("arme", g_wheel.weapon);
    for (const auto& r : all) if (r.fitted()) one("porte", r.item());
    for (const auto& s : g_wheel.spots) for (const uint32_t c : s.choices) if (c && c != s.on) one("choix", c);
}
void settle() { for (auto& s : g_wheel.spots) s.kept = s.on, s.want(s.on); } // on part de la piece montee
// Le grossissement, ecrit en bas a gauche de la carte de la lunette (maquette de DevilFlippy)
std::string zoom_of(uint32_t item) { // « ×1 » pour un point rouge, sinon ce que dit le nom de la lunette
    const auto it = g_table.names.find(item);
    if (it == g_table.names.end()) return "";
    const std::string& n = it->second;
    const size_t x = n.find("×");
    if (x == std::string::npos) return "×1";
    const size_t a = n.rfind(' ', x), from = a == std::string::npos ? 0 : a + 1;
    return "×" + n.substr(from, x - from);
}
memoire::Memory g_memory;
prereglages::Panel g_panel; // le prereglage ouvert ; l'arme, les notes et les cases le montrent avant qu'il soit charge
uint32_t kept_of(const roue::Spot& s) { uint32_t part; return g_panel.preview(g_memory, g_wheel, s, part) ? part : s.kept; }
uint32_t looked_at(const roue::Spot& s) { if (g_panel.open()) return kept_of(s); return s.pick < s.choices.size() ? s.choices[s.pick] : s.on; }
// Deuxieme page : ce que la piece regardee entrainerait ailleurs. Calcule seulement quand la page change ; l'arme, les barres et les yeux le montrent.
struct Plan {
    std::vector<uint32_t> of;               // ce pour quoi il a ete calcule
    std::vector<roue::Wheel::Change> more;
    bool good = true; uint32_t blame = 0;
    void update() {
        std::vector<uint32_t> now;
        const int i = g_wheel.hover;
        if (g_wheel.full() && !g_panel.open() && i >= 0 && i < (int)g_wheel.spots.size()) {
            now = {g_wheel.weapon, (uint32_t)i, looked_at(g_wheel.spots[i])};
            for (const auto& s : g_wheel.spots) now.push_back(s.kept);
        }
        if (now == of) return;
        of = std::move(now); more.clear(); good = true; blame = 0;
        if (!of.empty() && of[2] != g_wheel.spots[i].kept) good = g_wheel.resolve(i, of[2], more, blame);
    }
} g_plan;
// la piece que la page montre dans cette case : regardee, entrainee par elle, ou retenue
uint32_t shown_in(const roue::Spot& s) {
    const int i = int(&s - g_wheel.spots.data());
    if (i == g_wheel.hover) return looked_at(s);
    for (const auto& c : g_plan.more) if (c.spot == i) return c.part;
    return kept_of(s);
}
// « Garde-main Tactical Long » : le nom seul ne dit pas de quelle piece il s'agit
std::string named_part(const roue::Spot& s, uint32_t part) { return (s.page() ? g_table.say(roue::kKindName[s.kind]) + " " : "") + g_table.name(part); }
std::string consequences() { // dit avant de valider ce qui serait retire ou change ailleurs
    std::string off, on;
    for (const auto& c : g_plan.more) {
        const roue::Spot& s = g_wheel.spots[c.spot];
        auto& list = c.part ? on : off;
        list += (list.empty() ? "" : ", ") + named_part(s, c.part ? c.part : s.kept);
    }
    if (!g_plan.good) {
        for (const auto& s : g_wheel.spots) if (g_plan.blame && (s.kept == g_plan.blame || s.on == g_plan.blame)) return g_table.say("does not fit:") + " " + named_part(s, g_plan.blame);
        return g_table.say("does not fit this weapon as it is");
    }
    std::string out = off.empty() ? "" : g_table.say("Also removes:") + " " + off;
    if (!on.empty()) out += (out.empty() ? "" : ". ") + g_table.say("Also fits:") + " " + on;
    return out;
}

// Le panneau des notes : les chiffres suivent les pieces retenues, l'ecart de la piece regardee se montre en vert ou en rouge.
std::vector<uint32_t> g_worn; // toutes les pieces montees sur l'arme, au moment ou la page l'a lue
std::array<float, 4> g_off{}; // ce que le jeu compte en plus ou en moins de notre calcul (silencieux range par R)
bool g_notes = false;         // notre calcul redonne bien les chiffres du jeu pour cette arme
std::array<jauges::Line,4> g_lines{};
uint64_t g_sheet_root{}, g_sheet_data{};
bool g_trunk_only = false;     // [Customize] TrunkOnly
bool g_trunk_screen = false;   // la page est ouverte dans l'inventaire du coffre
std::vector<uint32_t> with(bool looking) { // les pieces portees, choix de la page compris
    std::vector<uint32_t> all = g_worn;
    for (const roue::Spot& s : g_wheel.spots) {
        const uint32_t part = looking ? shown_in(s) : s.kept;
        if (part == s.on) continue;
        if (const auto at = std::find(all.begin(), all.end(), s.on); at != all.end()) all.erase(at);
        if (part) all.push_back(part);
    }
    for (const auto& b : g_wheel.swaps([&](const roue::Spot& s) { return !looking ? s.kept : &s - g_wheel.spots.data() == g_wheel.hover ? looked_at(s) : kept_of(s); }))
        if (const auto at = std::find(all.begin(), all.end(), b.was); at != all.end()) *at = b.part;
    return all;
}
void read_worn(const std::vector<montage::Record>& all) { g_worn.clear(); for (const auto& r : all) if (r.fitted()) g_worn.push_back(r.item()); }
bool g_stats = true; // [Options] Statistiques : barres, ecarts et pastilles suivent la roue
bool g_hiddenSheet = false;
qmw::Options g_optionsRoue{};
bool g_ready = false;
dissimulation::Link g_conceal; // les yeux et les raisons d'Under Cover Carry
bool g_eyes = true;             // [Options.Display.Icons] ConcealmentEyes
void check_notes() { // avant d'ecrire quoi que ce soit : le calcul doit redonner les chiffres du jeu
    g_lines = {};
    g_sheet_root = g_view.root;
    g_sheet_data = page::peek<uint64_t>(g_view.root + 0x168);
    const auto rows = effets::panel(g_view.root);
    const auto sum = effets::total(g_wheel.weapon, g_worn);
    int same = 0, known = 0;
    for (const auto& m : rows) if (const int k = effets::kind_of(m.label); k >= 0) ++known, same += std::fabs(m.value - sum[k]) < .06f;
    g_notes = g_stats && known && same == known;
    g_off = {};
    say("NOTES calculees %.1f %.1f %.1f %.1f : %d justes sur %d", sum[0], sum[1], sum[2], sum[3], same, known);
}
// Les pastilles MODIF suivent les pieces retenues : le jeu laisse la lampe grisee alors qu'elle est montee (essais 7 et 8)
const std::vector<uint64_t> kChipIcons{page::kSight, page::kMuzzle, page::kGrip, page::kAccessory, page::kMagazine};
int g_state_at = 0;
void follow_notes() { // l'arme relue en route : le panneau du jeu fait foi
    if (!g_notes) return;
    const auto sum = effets::total(g_wheel.weapon, g_worn);
    for (const auto& m : effets::panel(g_view.root)) if (const int k = effets::kind_of(m.label); k >= 0) g_off[k] = std::fabs(m.value - sum[k]) < .06f ? 0 : m.value - sum[k];
}
std::map<uint64_t, uint32_t> g_state_was; // image -> etat du jeu a l'ouverture
struct Mod { int kind, from_right; bool on; };
std::vector<Mod> g_mods; // pastilles MODIF a redessiner : le jeu garde celles de l'ouverture, meme si leur etat change (captures du 27/12)
void read_chips() {
    const auto all = effets::chips(g_view.root, kChipIcons);
    g_state_at = all.empty() ? 0 : effets::kState; g_state_was.clear();
    static int told = 0;
    if (told++ < 6) {
        say("MODIF %u pastilles, etat en +%X", (unsigned)all.size(), g_state_at);
        for (const auto& c : all) {
            uint32_t w[14]; char t[160]; int n = 0;
            if (page::copy(c.at + 8, w, sizeof w)) for (const uint32_t v : w) n += snprintf(t + n, sizeof t - n, " %08X", v);
            t[n] = 0; say("  %016llX :%s", c.icon, t);
        }
    }
    if (g_state_at) for (const auto& c : all) g_state_was[c.icon] = page::peek<uint32_t>(c.at + g_state_at);
}
void show_chips(bool back) {
    if (!g_stats) { g_mods.clear(); return; }
    if (!g_state_at) return;
    static uint64_t next = 0; static std::vector<uint32_t> last; // la recherche coute des centaines de lectures : sur changement, sinon deux fois par seconde
    std::vector<uint32_t> set{g_wheel.weapon, back};
    for (const auto& s : g_wheel.spots) set.push_back(back ? s.on : kept_of(s));
    if (set == last && GetTickCount64() < next) return;
    last = set; next = GetTickCount64() + 500;
    g_mods.clear();
    if (back) return;
    constexpr uint64_t of[] = {page::kSight, page::kSight, page::kMuzzle, page::kGrip, page::kAccessory, page::kMagazine};
    for (const auto& c : effets::chips(g_view.root, kChipIcons)) {
        const auto was = g_state_was.find(c.icon);
        if (was == g_state_was.end() || c.icon == page::kAccessory) continue; // la lampe : le jeu la montre grisee meme montee
        int kind = -1; bool fitted = false; // un silencieux range par R reste monte ici, comme pour le jeu
        for (const auto& s : g_wheel.spots) if (!s.page() && of[s.kind] == c.icon) kind = s.kind, fitted |= kept_of(s) != 0;
        if (kind < 0) continue;
        const uint32_t want = fitted ? 2 : c.icon == page::kGrip ? was->second : 1; // la poignee : le jeu l'allume meme sans poignee avant ; releve a l'essai 9 : 2 allumee, 1 grisee
        if (want == was->second) continue;
        int after = 0; // les pastilles se suivent en memoire, la derniere est a droite
        const uint64_t type = page::peek<uint64_t>(c.at);
        while (after < 7 && type && page::peek<uint64_t>(c.at + 0x20ull * (after + 1)) == type) ++after;
        if (after < 7) g_mods.push_back({kind, after, want == 2});
    }
}
void show_notes(bool back = false) { // back : les pieces vraiment montees, en quittant la page
    if (g_hiddenSheet) return;
    show_chips(back);
    if (!g_notes || !g_sheet_data || g_view.root != g_sheet_root ||
        page::peek<uint64_t>(g_view.root + 0x168) != g_sheet_data) return;
    if (back || page::peek<int>(g_view.root + page::kFocus) != g_focus) {
        for (const auto& m : effets::panel(g_view.root))
            if (const int k=effets::kind_of(m.label); k>=0 && g_lines[k].address==m.at)
                g_lines[k].set(m,m.value,m.value,tell,redraw);
        return;
    }
    const auto now = effets::total(g_wheel.weapon, with(false)), next = effets::total(g_wheel.weapon, with(true));
    int row = 0;
    for (const auto& m : effets::panel(g_view.root)) {
        const int k = effets::kind_of(m.label), at = row++;
        if (k < 0) continue;
        const float a = now[k] + g_off[k], b = next[k] + g_off[k];
        g_lines[k].set(m,a,b,tell,redraw);
        (void)at;
    }
}

// Ce que la page a choisi : une ligne par emplacement change. Montees une fois la roue fermee, puis l'arme est reprise en main une seule fois.
// Un prereglage ou « la piece d'avant » changent seulement les pieces retenues : ils passent aussi par ici.
struct Order { montage::Guid gun; uint32_t weapon, slot, part, was; }; // was : la piece montee avant, a enlever du modele
std::vector<Order> g_orders, g_done;
uint64_t g_run_at = 0;
int g_again = 0;
bool g_showing = false;
void commit() { // la page se ferme : ses choix remplacent ceux deja en attente pour cette arme
    std::erase_if(g_orders, [](const Order& o) { return o.gun == g_wheel.gun; });
    for (const auto& b : g_wheel.swaps([](const roue::Spot& s) { return s.kept; })) { // d'abord le garde-main, puis ce qu'il porte
        g_orders.push_back({g_wheel.gun, g_wheel.weapon, b.slot, b.part, b.was});
        say("CHOIX garde-main : %08X -> %08X", b.was, b.part);
        for (const auto& s : g_wheel.spots) if (s.kept && s.kept == s.on) for (const auto& r : g_wheel.parts_) if (r.fitted() && r.slot() == s.slot && r.parent() == b.old)
            g_orders.push_back({g_wheel.gun, g_wheel.weapon, s.slot, s.kept, 0}), say("CHOIX %s remontee sur le nouveau garde-main", roue::kKindName[s.kind]);
    }
    const auto order = [](const roue::Spot& s) {
        g_orders.push_back({g_wheel.gun, g_wheel.weapon, s.slot, s.kept, s.on});
        say("CHOIX %s : %08X -> %08X", roue::kKindName[s.kind], s.on, s.kept);
    };
    if (!g_wheel.full()) { for (const auto& s : g_wheel.spots) if (s.kept != s.on) order(s); }
    else for (const int i : g_wheel.order_of_changes()) {
        const auto& s = g_wheel.spots[i];
        if (s.kept != s.on) { order(s); continue; }
        g_orders.push_back({g_wheel.gun, g_wheel.weapon, s.slot, s.kept, 0}); // inchangee, mais portee par une piece remplacee
        say("CHOIX %s remontee sur sa nouvelle piece", roue::kKindName[s.kind]);
    }
    if (memoire::note(g_memory, g_wheel) && !g_memory.save()) say("MEMOIRE pas enregistree");
    g_run_at = 0; g_again = 0;
}

// Uniquement pour la transparence du modele 3D ou le robot. Aucun droit ne depend de la voiture trouvee.
montage::Ped open_trunk_near(montage::Ped p, arme3d::Vec at, bool any = false) {
    alignas(16) uint64_t out[4] = {}; arme3d::call(0x05DEF27D30079634, {p.a, p.b, (uint64_t)out}); // GET_PED_NEARBY_VEHICLES
    uint8_t head[0x28] = {}; uint64_t all[2 * 32] = {};
    if (out[0] < 0x10000 || !page::copy(out[0], head, sizeof head)) return {};
    uint32_t n, size; memcpy(&n, head + 8, 4); memcpy(&size, head + 16, 4);
    if (!n || n > 32 || size != 16 || !page::copy(out[0] + 0x28, all, n * 16)) return {};
    montage::Ped best; float least = any ? 60.f : 6.f;
    for (uint32_t i = 0; i < n; ++i) {
        const uint64_t a = all[2 * i], b = all[2 * i + 1]; if (!(a | b)) continue;
        const auto w = arme3d::vec(0x6C660BB25792A0F9, {a, b, 1}); const float d = std::hypot(w.x - at.x, w.y - at.y);
        if (!(d < least)) continue;
        uint64_t r[2] = {}; arme3d::call(0x098A5D55219FEBD4, {a, b, 5}, r); const float open = arme3d::number(r[0]);
        if (any || (open > .3f && open < 2)) best = {a, b}, least = d;
    }
    say("COFFRE %u voiture(s) autour, coffre ouvert %s", n, best.a | best.b ? "trouve" : "aucun");
    return best;
}
void load_mounts(int screen = 0) { // hors de Personnaliser, aucun acces atelier
    g_wheel.shop.clear();
    g_trunk_screen = screen == page::kTrunkScreen;
    g_wheel.workshop = page::workshop(screen, settings::flag(g_ini, "Customize", "TrunkWorkshop"));
    g_wheel.everything = settings::flag(g_ini, "Cheats", "UnlockAllParts");
    g_wheel.can_remove = settings::flag(g_ini, "Customize", "RemoveLastOptic");
    if (!settings::flag(g_ini, "Customize", "LockFirstOptic")) return; // aucun verrou : chaque arme comme « field »
    for (const auto& m : regles::kMounts) {
        const auto it = g_table.names.find(m.gun); const char* const key = it == g_table.names.end() ? "?" : it->second.c_str();
        const std::string where = settings::text(g_ini, "OpticMounts", key);
        if (where.empty() ? m.shop : !_stricmp(where.c_str(), "shop")) g_wheel.shop.push_back(m.gun);
    }
}
bool g_direct = true; // les pieces changees sur l'arme tenue, sans la ranger ; non : elle est rangee puis reprise
void load_options() { // relus a chaque ouverture ; une valeur fausse laisse le reglage d'origine
    const auto on = [](const char* section, const char* key) { return settings::flag(g_ini, section, key); };
    const auto real = [](const char* key, float low, float high) { return settings::number(g_ini, "Preview", key, low, high); };
    auto& a = arme3d::g_setup;
    a.on = on("Preview", "Show"); a.mask = on("Preview", "Sharp"); a.light = on("Preview", "Light"); a.front = on("Preview", "AvoidObstacles");
    a.glow = real("LightStrength", 1, 1000) / 100;
    a.zone = (int)real("Position", 1, 4); a.backdrop = (int)real("Background", 0, 2); a.fill = real("Size", .3f, 1); a.turn = real("Angle", -1.2f, 1.2f);
    slot_icons::enabled = on("Display", "StateIcons");
    g_eyes = on("Display", "ConcealmentEyes");
    g_stats = on("Display", "StatBars");
    g_trunk_only = on("Customize", "TrunkOnly");
    g_wheel.all_parts = on("Customize", "TrunkParts") && on("Customize", "TrunkWorkshop");
    g_direct = on("Advanced", "DirectMounting");
    g_optionsRoue = qmw::Options::depuisIni(g_ini);
    icones::g_photos = on("Advanced", "PhotoIcons");
    g_controller.configure(on("Controller", "Enabled"), g_ini);
}
montage::Ped gun_object(montage::Ped p, montage::Guid gun);
bool dress_held(montage::Ped p, const montage::Record& gun) { // comme l'arme de l'apercu : enlever l'ancienne piece, ajouter la nouvelle
    const montage::Ped o = gun_object(p, gun.guid());
    if (!(o.a | o.b)) { say("DIRECT arme tenue introuvable"); return false; }
    const auto box = [&](const char* when) {
        alignas(16) float a[4] = {}, b[4] = {};
        arme3d::call(0x5BEB396E809C3855, {o.a, o.b, (uint64_t)a, (uint64_t)b});
        say("DIRECT %s : x %.3f a %.3f, z %.3f a %.3f", when, a[0], b[0], a[2], b[2]);
    };
    bool good = true;
    box("avant");
    for (const Order& d : g_done) if (d.gun == gun.guid() && d.was != d.part) {
        uint64_t off[2] = {}, on[2] = {};
        if (d.was) arme3d::call(0x097C22FBD51D88D4, {o.a, o.b, d.was}, off);
        if (d.part) arme3d::add_to(o.a, o.b, {d.part}, on);
        say("DIRECT %08X : %08X retiree %d, %08X ajoutee %d", d.slot, d.was, (int)(off[0] & 0xFF), d.part, (int)(on[0] & 0xFF));
        if (d.part && !(on[0] & 0xFF)) good = false;
    }
    box("apres");
    return good;
}
bool waiting() { return !g_orders.empty() || !g_done.empty() || g_showing || g_wheel.busy(); }
void run(montage::Ped p, uint64_t now) { // roue fermee, aucun montage en cours : le suivant
    if (!g_run_at) g_run_at = now;
    montage::Record r;
    const bool hand = montage::in_hand(p, r);
    if (!g_orders.empty()) {
        const Order o = g_orders.front();
        const bool held = hand && r.guid() == o.gun;
        if (now - g_run_at < (held ? 250u : 1500u)) return; // le jeu finit de sortir l'arme
        g_orders.erase(g_orders.begin()); g_done.push_back(o);
        g_wheel.job.redraw = false;
        g_wheel.job.only_bought = !g_wheel.everything;
        g_wheel.job.start(o.slot, o.part, held ? nullptr : &o.gun);
        return;
    }
    if (g_showing) { // l'arme est revenue : le jeu a pu sortir un autre exemplaire, qui recoit les memes pieces
        g_showing = false;
        const int inv = montage::inventory(p);
        if (hand && g_again++ < 3) for (const Order& o : g_done)
            if (o.weapon == r.item() && !(o.gun == r.guid()) && montage::fitted(inv, r.guid(), o.slot) != o.part) g_orders.push_back({r.guid(), o.weapon, o.slot, o.part, montage::fitted(inv, r.guid(), o.slot)});
        g_done.clear();
        if (!g_orders.empty()) say("AUTRE exemplaire en main, %u piece(s) a y mettre", (unsigned)g_orders.size());
        return;
    }
    if (hand && std::any_of(g_done.begin(), g_done.end(), [&](const Order& o) { return o.gun == r.guid(); })) {
        if (g_direct && dress_held(p, r)) { g_done.clear(); return; }
        g_showing = true;
        g_wheel.job.show_again(r.guid(), r.item());
    } else g_done.clear();
}
template <class T> void set(page::Card& c, int at, T v) { memcpy(c.b + at, &v, sizeof v); }

// Le jeu ne propose Personnaliser que si l'arme a une lampe ou un silencieux (essai 4 : les deux retires, plus de page). La page s'ouvre alors
// d'elle-meme : le mode est ecrit par nous, et retire par nous.
bool g_mine = false;
bool g_lamp_touched = false, g_lamp_want = false;   // lampe basculee dans la page, a verifier une fois la roue fermee
uint64_t g_lamp_at = 0;
montage::Guid g_lamp_gun;
void mode(uint8_t on) { page::put(g_view.root + page::kModify, &on, 1, tell); g_mine = on != 0; }
uint32_t weapon_of(uint64_t picture) {
    const bool parts = g_wheel.all_parts && page::screen_id() == page::kTrunkScreen; // une arme qui n'a que des pieces de la deuxieme page ne s'ouvre qu'au coffre
    for (const auto& w : g_table.places) if (page::shows(w.first, picture)) return g_wheel.usable(w.first, parts) ? w.first : 0;
    return 0;
}
montage::Ped gun_object(montage::Ped p, montage::Guid gun) {
    alignas(16) uint64_t guid[4] = {gun.a, gun.b, 0, 0}, out[2] = {};
    const uint64_t args[2] = {(uint32_t)montage::inventory(p), (uint64_t)guid};
    native(0x6C2584EC05513F56, args, 2, out);
    return {out[0], out[1]};
}
int lamp_on(montage::Ped p, montage::Guid gun) { // -1 : arme non sortie
    const montage::Ped o = gun_object(p, gun);
    return o.a | o.b ? montage::native_true(0x0EDAF24C4F42011D, o) : -1;
}
int seat(int spot) { return kSeat[g_wheel.spots[spot].cell()]; } // toujours la meme place, quelle que soit l'arme (demande de DevilFlippy, 26/12)
slot_icons::Selection active_slots{};
bool locked(int cell) { return active_slots.kind[cell]>=0 && active_slots.index[cell]<0; } // une place sans emplacement, sur la deuxieme page, ne montre rien
int first_open() { for (int i = 0; i < (int)g_wheel.spots.size(); ++i) if (!g_wheel.spots[i].nothing() && g_wheel.spots[i].page() == g_wheel.page) return i; return 0; }
// La piece regardee ou retenue, et celle dont la carte montre l'image : « retirer » montre la piece montee, ou la premiere possedee, sous une croix
uint32_t now_on(int k) { return shown_in(g_wheel.spots[k]); }
slot_icons::Visual visuals[roue::kKinds]; // une par place de la roue
bool g_stowed = false;
bool lit(int k) { return visuals[g_wheel.spots[k].cell()].state==slot_icons::State::fitted; }
uint32_t pictured(int k) {
    const roue::Spot& s = g_wheel.spots[k];
    if (const uint32_t item = now_on(k)) return item;
    if (s.kept) return s.kept;
    if (s.on) return s.on;
    for (const uint32_t x : s.choices) if (x) return x;
    return 0;
}
// One decision per slot shared by the native card and the overlay.
bool g_warmed = false; // the normal wheel was shown on this tick
void prepare_icons() {
    using namespace slot_icons;
    active_slots.update(g_wheel);
    for (int cell=0;cell<roue::kKinds;++cell) {
        const int kind=active_slots.kind[cell];
        const bool focus = kSeat[cell]==g_focus;
        const int idx=active_slots.index[cell];
        auto& v=visuals[cell];
        if(kind<0) { v={}; continue; }
        if(idx<0) { v=resolve(kind, State::locked, {}, focus); continue; }
        const auto& spot=g_wheel.spots[idx];
        const uint32_t part=now_on(idx);
        const auto it=g_table.names.find(pictured(idx));
        const std::string_view label=it==g_table.names.end()?std::string_view{}:it->second;
        const bool off=g_stowed && kind==2 && part==spot.on && label.find("Suppressor")!=label.npos;
        v=resolve(kind,classify(spot,part,off),label,focus);
        if (!kind && !v.picture && v.state==State::fitted && it!=g_table.names.end()) {
            icones::ready();
            v.reticle=icones::of(0,it->second,"",true);
        }
    }
}
void draw_slot(int cell, float x,float y,bool named){
    using namespace dessin;
    const auto& v=visuals[cell];
    const int kind=active_slots.kind[cell];
    if(v.picture)return;
    const float h=named?.056f:.077f, w=h*(192.f/114.f);
    y+=named?.002f:0;
    if(v.texture>=0)icones::g_draw(v.texture,sx(x-w/2),sy(y-h/2),w/g_ratio,h,1);
    else if(v.reticle<0 && kind<roue::kKinds){
        const uint32_t tint=v.state==slot_icons::State::locked?0x000000FF:
                            v.state==slot_icons::State::fitted?kTeal:kWhite;
        badge_glyph(kind,x,y,.030f,v.state==slot_icons::State::fitted,false,tint);
    }
    if(v.reticle>=0){
        // Artwork coordinates in the 192 x 114 card sprite. Leave room for the rim.
        const auto glass=slot_icons::glass(v.form);
        const float size=v.texture<0?h:h*glass.diameter/114.f;
        const float cy=y+(v.texture<0?0:h*(glass.center-57.f)/114.f);
        icones::g_draw(v.reticle,sx(x-size/2),sy(cy-size/2),size/g_ratio,size,1);
    }
}
void aim(float x, float y) { // la carte occupee la plus proche de la direction de la souris
    const float a = std::atan2(x, -y);
    const int was = g_wheel.hover;
    float best = 9;
    for (int i = 0; i < (int)g_wheel.spots.size(); ++i) {
        if (g_wheel.spots[i].nothing() || g_wheel.spots[i].page() != g_wheel.page) continue;
        const float d = std::fabs(std::remainder(a - seat(i) * .78539816f, 6.2831853f)) - (i == was ? .05f : 0); // on the border, the slot already chosen wins, as in the game
        if (d < best) best = d, g_wheel.hover = i;
    }
}
// Notre cadre sur la carte choisie, aux mesures relevees sur les captures (fractions de la hauteur de l'image) ; la roue du jeu dessine le reste
// Sous la roue : nos deux aides, ou ce qui vient d'etre fait pendant deux secondes. Place a verifier en jeu.
int g_hold = -1; float g_hold_part = 0; // la touche de prereglage maintenue, et depuis quelle part du temps voulu
std::string g_notice; uint64_t g_notice_until = 0;
void notice(const char* what, uint64_t now, int number = 0) { g_notice = dessin::say(what); if (number) g_notice += " (" + std::to_string(number) + ")"; g_notice_until = now + 2000; }
void draw_memory() {
    using namespace dessin;
    constexpr float y = .395f, size = .017f;
    if (!g_panel.open() && GetTickCount64() < g_notice_until) { fit(capitals(g_notice), 0, y - .0105f, size + .003f, .80f, kWhite); return; }
    if (g_panel.open()) { prereglages::draw(g_panel, g_memory, g_wheel, g_table, g_keys); return; }
    if (!g_wheel.unique) prereglages::list(g_memory, g_wheel, g_table, g_keys, g_hold, g_hold_part); // ranges par modele : une unique n'en a pas
}
// Sous la roue, sur un fond sombre : pourquoi l'arme ne se cache pas, et pourquoi ses pieces sont bloquees
void draw_reason(const std::string& s) {
    using namespace dessin;
    if (s.empty()) return;
    constexpr float y = .3680f, size = .0185f;
    const float most = std::min(.80f, g_ratio - .90f); // la fiche de l'arme commence a .43 du bord droit
    const std::string u = capitals(s);
    const float wide = std::min(most, width(u.c_str(), size)) + .020f;
    box(-wide / 2, y - .0130f, wide, .026f, 0x15151CA0);
    fit(u, 0, y - size * .62f, size, most, kWhite, false);
}
// Au coffre, au-dessus du nom de l'arme : les deux pages, et la touche qui passe de l'une a l'autre
std::string family(const roue::Spot& s, uint32_t part) { // le nom de la case ; une crosse qui se raccourcit le dit, car elle compte pour cacher l'arme
    const auto how = g_conceal.linked ? regles::stock_of(part) : regles::Stock::fixed;
    return dessin::capitals(dessin::say(how == regles::Stock::folding ? "Folding stock" : how == regles::Stock::collapsible ? "Collapsible stock" : roue::kKindName[s.kind]));
}
void draw_pages() {
    using namespace dessin;
    if (!g_wheel.full() || !g_wheel.has_page(1) || g_panel.open()) return;
    constexpr float y = -.3900f, size = .0200f, gap = .014f;
    const std::string left = capitals(dessin::say("Attachments")), right = capitals(dessin::say("Weapon parts"));
    const float a = std::min(width(left.c_str(), size), .22f), b = std::min(width(right.c_str(), size), .22f);
    const auto& keys = g_keys.now(touches::page);
    static float kw = .030f;
    const float mid = keys.empty() ? gap : kw + 2 * gap, all = a + mid + b, x = -all / 2;
    box(x - gap, y - .0170f, all + 2 * gap, .0340f, 0x15151CB8);
    const bool second = g_wheel.page == 1;
    fit(left, x + a / 2, y - size * .62f, size, .22f, second ? 0x9A9AA0FF : kWhite, false);
    fit(right, x + a + mid + b / 2, y - size * .62f, size, .22f, second ? kWhite : 0x9A9AA0FF, false);
    const float from = second ? x + a + mid : x;
    box(from, y + .0130f, second ? b : a, .0025f, kTeal);
    if (!keys.empty()) kw = key(keys[0], x + a + gap, y, true);
}
std::string g_title; // le nom de l'arme comme le jeu l'ecrivait au centre
uint32_t g_name_label = 0;
// « part » est choisie au coffre : elle, et ce qu'elle entraine dans les autres cases. La ligne sous la roue l'a dit avant ; elle le redit un instant.
void pick_part(int i, uint32_t part, uint64_t now) {
    g_wheel.spots[i].want(part); g_plan.update();
    const std::string also = consequences();
    std::vector<roue::Wheel::Change> more; uint32_t blame = 0;
    const uint32_t was = g_wheel.spots[i].kept;
    const bool good = g_wheel.choose(i, part, more, blame);
    say("RETENU %s : %08X -> %08X%s", roue::kKindName[g_wheel.spots[i].kind], was, part, good ? "" : ", refuse");
    for (const auto& c : more) say("RETENU avec, %s : %08X", roue::kKindName[g_wheel.spots[c.spot].kind], c.part);
    if (!good) say("REFUS %08X, a cause de %08X", part, blame);
    if (!also.empty()) g_notice = also, g_notice_until = now + 3000;
}
void hiddenSheet() {
    using namespace dessin;
    const auto now = effets::total(g_wheel.weapon, with(false));
    const auto next = effets::total(g_wheel.weapon, with(true));
    constexpr const char* labels[] = {"Damage","Accuracy","Handling","Range"};
    const float x = g_ratio * .5f - .43f;
    box(x,.126f,.4f,.054f,0x191925EB);
    fit(capitals(g_title),x+.2f,.137f,.026f,.37f,kTeal,false);
    box(x,.18f,.4f,.24f,0x222231B0);
    for (int i=0;i<4;i++) {
        const float y=.186f+i*.06f;
        char number[16]; snprintf(number,sizeof number,"%.1f",next[i]);
        text(g_table.say(labels[i]).c_str(),x+.012f,y,.022f,kWhite,0,false);
        text(number,x+.366f,y,.022f,kWhite,1,false);
        const float a=now[i]*.0376f,b=next[i]*.0376f;
        box(x+.011f,y+.029f,.378f,.012f,0x171724FF);
        box(x+.012f,y+.030f,.376f,.010f,0x797985FF);
        box(x+.012f,y+.030f,std::min(a,b),.010f,kWhite);
        if (std::fabs(b-a)>.0001f)
            box(x+.012f+std::min(a,b),y+.030f,std::fabs(b-a),.010f,b>a?0x59E899FF:0xFA5454FF);
        box(x+.010f+a,y+.026f,.004f,.018f,0x141420FF);
        box(x+.011f+a,y+.027f,.002f,.016f,kWhite);
    }
}
void draw_choice(LONG width, LONG height) {
    if (g_wheel.hover < 0 || height <= 0) return;
    using namespace dessin;
    g_ratio = arme3d::g_setup.ratio = (float)width / height;
    if (g_hiddenSheet && g_stats && g_optionsRoue.fiche) hiddenSheet();
    const bool sheet = page::peek<int>(g_view.root + page::kFocus) == g_focus; // au coffre, le jeu passe a une autre place et retire la fiche : nos barres flottaient seules
    const float up = g_trunk_screen ? 16.f / 2160 : 0.f; // la fiche du coffre a 120 de marge sous elle, celle de la roue 104
    if (sheet) for (const Mod& m : g_mods) badge(m.kind, g_ratio / 2 - .0574f - .0398f * m.from_right, .4031f - up - kCenter, .0149f, m.on);
    constexpr float at[8][2] = {{0, -.2517f}, {.2142f, -.1502f}, {.2702f, 0}, {.2142f, .1502f}, {0, .2517f}, {-.2142f, .1502f}, {-.2702f, 0}, {-.2142f, -.1502f}};
    constexpr float w = .1752f, h = .1120f, t = .0036f;
    for (int i = 0; i < (int)g_wheel.spots.size(); ++i) {
        const roue::Spot& m = g_wheel.spots[i];
        if (active_slots.index[m.cell()]!=i) continue;
        const uint32_t item = pictured(i);
        const bool shown = now_on(i) != 0; // retiree, ou emplacement vide : icone eteinte, la case reste choisissable
        const float px = at[seat(i)][0], py = at[seat(i)][1];
        const bool ours = seat(i) == g_focus; // la carte de l'arme : le jeu la cache, tout est a nous
        if (ours) card(at[seat(i)][0], at[seat(i)][1], lit(i));
        if (i == g_wheel.hover) for (int j = 0; j < 16; ++j) box(px - w / 2, py + .001f - h / 2 + h * .6f * j / 16, w, h * .6f / 16, 0xFFFFFF00u | (uint32_t)(0x70 * (16 - j) / 16));
        draw_slot(m.cell(), px, py, i == g_wheel.hover);
        if (m.page() && i != g_wheel.hover) fit(family(m, shown ? item : 0), px, py + h / 2 - .0200f, .0140f, w - .016f, kWhite); // ces pieces se reconnaissent moins bien a leur image
        if (m.kind == 0 && shown) if (const std::string z = zoom_of(item); !z.empty()) text(z.c_str(), px - w / 2 + .007f + dessin::width(z.c_str(), .023f) / 2, py + h / 2 - .030f, .023f, kWhite);
    }
    if (g_conceal.shown) for (const roue::Spot& m : g_wheel.spots) { // la piece regardee toujours, les autres seulement si elles empechent
        const int i = int(&m - g_wheel.spots.data());
        if (active_slots.index[m.cell()] != i) continue;
        const int state = i == g_wheel.hover ? g_conceal.seen : i < (int)g_conceal.fitted.size() && g_conceal.fitted[i] == dissimulation::red ? dissimulation::red : 0;
        // Dehors, contre le haut de la case : visible d'un coup d'oeil, au-dessus des touches de la case choisie (Julien, 31/12)
        const float px = at[seat(i)][0], out = px < 0 ? -1.f : 1.f;
        if (state) eye(px + out * (w / 2 + .0190f), at[seat(i)][1] - h / 2 + .0085f, .0125f, state);
    }
    for (int cell = 0; cell < roue::kKinds; ++cell) if (locked(cell)) {
        const float* p = at[kSeat[cell]];
        if (kSeat[cell] == g_focus) card(p[0], p[1], false);
        draw_slot(cell,p[0],p[1],false);
    }
    draw_pages();
    if (!g_title.empty()) dessin::fit(capitals(g_title), 0, -.3560f, .0360f, .40f, kTeal);
    g_conceal.update(g_wheel, shown_in, shown_in);
    if (g_conceal.shown && g_conceal.gun) { // l'arme telle qu'elle est montree, et pourquoi elle ne se cache pas
        const float title = std::min(.40f, dessin::width(capitals(g_title).c_str(), .0360f));
        eye(-title / 2 - .030f, -.3350f, .0170f, g_conceal.gun);
    }
    if (!g_panel.open()) {
        std::string why = g_conceal.shown ? g_conceal.reason : "";
        if (g_wheel.unique) why = g_table.say("Unique weapon: its parts cannot be changed") + (why.empty() ? "" : ". ") + why;
        if (const std::string also = consequences(); !also.empty()) why = also;
        draw_reason(why);
    }
    const roue::Spot& s = g_wheel.spots[g_wheel.hover];
    const float cx = at[seat(g_wheel.hover)][0], cy = at[seat(g_wheel.hover)][1] + .001f, x = cx - w / 2, y = cy - h / 2;
    frame(x - t, y - t, w + 2 * t, h + 2 * t, t, kWhite);
    const int n = (int)s.choices.size(), pick = (int)s.pick;
    if (n && visuals[s.cell()].state!=slot_icons::State::locked && !g_panel.open()) { // sous la case (maquette de DevilFlippy, 27/12) : la touche qui retient la piece regardee, sinon celle de la piece d'avant
        const bool other = looked_at(s) != s.kept;
        const auto& keys = g_keys.now(other ? touches::valider : touches::derniere);
        if (!keys.empty() && (other || memoire::can_back(g_memory, g_wheel))) {
            static float kw = .045f;
            const std::string word = capitals(dessin::say(!other ? "Last part used" : looked_at(s) ? "Choose" : "Remove"));
            const float tw = std::min(dessin::width(word.c_str(), .017f), .170f), all = kw + .006f + tw, left = cx - all / 2, ky = y + h + t + .018f;
            box(left - .006f, ky - .0150f, all + .012f, .0300f, 0x15151CB8);
            kw = key(keys[0], left, ky, true);
            fit(word, left + kw + .006f + tw / 2, ky - .0105f, .017f, .170f, kWhite);
        }
    }
    { const uint32_t item = looked_at(s); dessin::fit(capitals(item ? g_table.name(item) : g_table.say(g_wheel.unique ? "Unique weapon" : s.nothing() ? "None owned" : "Empty")), cx, y + .004f, .0200f, w - .008f, kWhite); }
    draw_memory();
    if (s.page() && n < 2) fit(family(s, looked_at(s)), cx, y + h - .0265f, .0165f, w - .010f, kWhite);
    if (n < 2) return;
    if (!g_keys.now(touches::piece_avant).empty()) key(g_keys.now(touches::piece_avant)[0], cx - w / 2 - t - .0128f, cy);
    if (!g_keys.now(touches::piece_apres).empty()) key(g_keys.now(touches::piece_apres)[0], cx + w / 2 + t + .0128f, cy, true);
    char count[24]; snprintf(count, sizeof count, "%d / %d", pick + 1, n);
    if (s.page()) fit(family(s, looked_at(s)) + "  " + count, cx, y + h - .0265f, .0190f, w - .010f, kWhite);
    else text(count, cx, y + h - .0265f, .021f, kWhite);
}
int show() { // les cartes telles qu'on les veut ; rend le nombre de champs changes
    g_plan.update();
    prepare_icons();
    int n = 0;
    for (int i = 0; i < 8; ++i) {
        page::Card c = g_normal[i];
        for (const page::Field& f : page::kWritten) memset(c.b + f.at, 0, f.size);
        // une carte sans emplacement reste cachee : ni fond ni cadre vide
        set<uint8_t>(c, page::kEmpty, 1);
        if (i == g_focus) {
            // La carte de l'arme reste celle que le jeu a choisie : son nom, son panneau, R et la lampe restent alors les siens. Eteinte, l'ecran
            // passerait a la voisine et refuserait les autres (essais 2 et 3). Elle est seulement videe ; notre cadre est dessine par nous.
            set<uint8_t>(c, page::kEnabled, 1);
            // et cachee, avec le cadre du jeu : R et la lampe marchent quand meme (essai 4)
            page::copy(g_view.card[i] + 0x60, c.b + 0x60, 12);
            if (g_mine) set<uint8_t>(c, 0x62, 1); // « Retour »
        }
        for (int k = 0; k < (int)g_wheel.spots.size(); ++k) {
            const roue::Spot& s = g_wheel.spots[k];
            if (seat(k) != i || active_slots.index[s.cell()]!=k) continue;
            if (i == g_focus) continue; // celle-la reste cachee, nous la dessinons en entier
            const uint32_t item = pictured(k);
            set<uint8_t>(c, page::kVisible, 1);
            set<uint8_t>(c, page::kEnabled, item != 0);
            set<uint8_t>(c, page::kOwned, 1);
            set<uint8_t>(c, page::kEmpty, 0);
            set<uint8_t>(c, page::kTeal, lit(k));
            set<uint64_t>(c, page::kPicture, visuals[s.cell()].picture);
        }
        for (int cell = 0; cell < roue::kKinds; ++cell) if (kSeat[cell] == i && i != g_focus && locked(cell)) {
            set<uint8_t>(c, page::kVisible, 1); set<uint8_t>(c, page::kEnabled, 1); set<uint8_t>(c, page::kOwned, 1); set<uint8_t>(c, page::kEmpty, 0);
            set<uint8_t>(c, page::kTeal, 0); set<uint64_t>(c, page::kPicture, visuals[cell].picture);
        }
        n += page::put(g_view.card[i], c, redraw);
        g_last[i] = c;
    }
    const uint8_t yes = 1;
    for (const int at : page::kTabs) n += page::put(g_view.root + at, &yes, 1, tell);
    // Plus rien au centre, la place est a l'arme : les deux lignes du jeu montrent une etiquette blanche
    n += page::put(g_view.root + page::kCategory, &kBlank, 4, tell) + page::put(g_view.root + page::kName, &kBlank, 4, tell);
    return n;
}
void give_back(const char* why, bool keep = true) {
    if (!g_on) return;
    g_on = false; let_go();
    g_panel.close(); InterlockedExchange(&g_listen, 0);
    g_gun3d.close(any(touches::tenir));
    if (keep) commit();
    int n = 0, kept = 0;
    if (g_view.find()) {
        show_notes(true);
        if (g_mine) mode(0);
        if (g_lamp_touched) {
            g_lamp_touched = false;
            g_lamp_want = page::peek<uint8_t>(g_view.card[g_focus] + 0x65) != 0;
            g_lamp_gun = g_wheel.gun; g_lamp_at = GetTickCount64() + 1200;
        }
        for (int i = 0; i < 8; ++i) {
            page::Card back = g_normal[i];
            for (const page::Field& f : page::kWritten) { // ce que le jeu a deja remis reste
                uint8_t now[8];
                if (page::copy(g_view.card[i] + f.at, now, f.size) && memcmp(now, g_last[i].b + f.at, f.size)) ++kept, memcpy(back.b + f.at, now, f.size);
            }
            n += page::put(g_view.card[i], back, redraw);
        }
        n += page::put(g_view.root + page::kCategory, &g_category, 4, tell);
        if (g_name_label) n += page::put(g_view.root + page::kName, &g_name_label, 4, tell);
    }
    g_wheel.close();
    say("RENDU %s, %d champs, %d deja remis par le jeu", why, n, kept);
}
// l'exemplaire de cette arme : porte, vu en main, ou range a cote des armes portees
bool find_gun(montage::Ped p, uint32_t item, montage::Record& gun) {
    std::vector<montage::Record> all;
    montage::on_body(p, all, true);
    for (const auto& r : all) if (r.item() == item) { gun = r; say("  arme portee"); return true; }
    const int inv = montage::inventory(p);
    if (const auto it = g_seen.find(item); it != g_seen.end() && montage::read(inv, it->second, gun) && gun.item() == item) { say("  arme vue en main"); return true; }
    std::vector<montage::Guid> done;
    for (const auto& r : all) {
        montage::Record top;
        const montage::Guid g = r.parent();
        if (std::any_of(done.begin(), done.end(), [&](const montage::Guid& d) { return d == g; }) || !montage::read(inv, g, top)) continue;
        done.push_back(g);
        say("  porteur %08X, %u objets", top.item(), top.kids());
        for (uint32_t i = 0; i < top.kids() && i < 400; ++i) if (montage::child(inv, g, i, gun) && gun.item() == item) { say("  arme rangee, rang %u", i); return true; }
    }
    return false;
}
#ifdef QMW_TRACE_PAD
// Trial builds only: every gate between the controller and Customize, one line per change while a button is held.
void trace_pad(uint64_t now) {
    struct Seen {
        uint32_t held; int source, screen, control, view, weapons, modify, prompt, focus, front; uint32_t weapon;
        bool operator==(const Seen&) const = default;
    };
    static Seen last{};
    static uint64_t since = 0;
    static int lines = 0;
    Seen s{};
    s.held = g_pad.held; s.source = g_controller.state.source;
    if (s.held) {
        HWND w = nullptr;
        page::View v;
        s.front = front(w); s.control = page::control() != 0; s.screen = page::screen_id(); s.view = v.find(); s.focus = -1;
        if (s.view) {
            s.weapons = page::peek<uint8_t>(v.root + page::kTabWeapon); s.modify = page::peek<uint8_t>(v.root + page::kModify);
            s.prompt = page::peek<uint8_t>(v.root + page::kModifyPrompt); s.focus = page::peek<int>(v.root + page::kFocus);
            if (s.focus >= 0 && s.focus < 8) s.weapon = weapon_of(page::peek<uint64_t>(v.card[s.focus] + page::kPicture));
        }
    }
    if (s == last || lines >= 1500) return;
    ++lines;
    say("MANETTE trace +%llu ms : boutons %04X (LB %d RT %d) source %d, devant %d, ecran %d/%d, roue %d armes %d mode %d invite %d, carte %d arme %08X, page %d",
        (unsigned long long)(since ? now - since : 0), s.held, g_pad.down(manette::LB), g_pad.down(manette::RT), s.source, s.front, s.control, s.screen,
        s.view, s.weapons, s.modify, s.prompt, s.focus, s.weapon, int(g_on));
    last = s; since = now;
}
#endif
bool take(montage::Ped p) { // le joueur vient d'entrer dans Personnaliser
    load_options();
    const int screen = page::screen_id();
    if (page::kept_shut(screen, g_trunk_only)) { say("REFUS hors du coffre, ecran %d", screen); return false; }
    g_focus = page::peek<int>(g_view.root + page::kFocus);
    if (!g_have || g_focus < 0 || g_focus > 7) { say("REFUS carte %d", g_focus); return false; }
    for (int i = 0; i < 8; ++i) if (!page::copy(g_view.card[i], g_last[i].b, page::kSize)) return false;
    uint64_t shown; memcpy(&shown, g_last[g_focus].b + page::kPicture, 8);
    const uint32_t item = weapon_of(shown);
    say("CARTE %d, image %016llX, arme %08X %s", g_focus, shown, item, item ? g_table.name(item).c_str() : "non reconnue");
    load_mounts(screen);
    say("ECRAN id %d coffre %d atelier %d", screen, g_trunk_screen, g_wheel.workshop);
    say("NOMS des viseurs %s", g_table.true_sights ? "reels" : "du jeu");
    montage::Record gun;
    const auto carry = GetModuleHandleW(L"UnderCoverCarry.asi");
    const auto hidden = carry ? reinterpret_cast<BOOL(*)(int,uint32_t,montage::Guid*)>(GetProcAddress(carry,"QmwHiddenGuid")) : nullptr;
    alignas(16) montage::Guid id{};
    g_hiddenSheet = item && screen==4 && hidden && hidden(g_focus,item,&id);
    if (g_hiddenSheet) {
        if (!montage::read(montage::inventory(p),id,gun) || gun.item()!=item || !(gun.guid()==id)) return false;
        say("FICHE dissimulee %08X guid=%016llX%016llX",item,id.a,id.b);
    } else if (!item || !find_gun(p, item, gun)) { say("REFUS exemplaire non trouve"); return false; }
    if (!g_wheel.show(p, gun)) { say("REFUS arme %08X sans emplacement", gun.item()); return false; }
    if (g_wheel.unique) say("ARME UNIQUE, pieces bloquees");
    settle();
    for (const Order& o : g_orders) if (o.gun == g_wheel.gun) for (auto& s : g_wheel.spots) if (s.slot == o.slot && std::find(s.choices.begin(), s.choices.end(), o.part) != s.choices.end()) s.kept = o.part, s.want(o.part); // choisi juste avant, pas encore monte
    for (const auto& s : g_wheel.spots) say("  %s %08X : monte %08X, %u choix", roue::kKindName[s.kind], s.slot, s.on, (unsigned)s.choices.size());
    if (std::find(g_wheel.shop.begin(), g_wheel.shop.end(), item) != g_wheel.shop.end()) say("ADAPTATEUR armurerie");
    g_wheel.page = !g_wheel.has_page(0) && g_wheel.has_page(1);
    g_wheel.hover = first_open();
    g_stowed = page::peek<uint8_t>(g_view.card[g_focus] + 0x68) && !page::peek<uint8_t>(g_view.card[g_focus] + 0x69);
    g_lamp_touched = false; g_lamp_at = 0;
    { // le nom de l'arme, tel que le jeu l'affiche ; notre table en secours
        char name[128] = {};
        const uint32_t label = page::peek<uint32_t>(g_view.root + page::kName);
        const uint32_t from = label && label != kBlank ? label : g_name_label;
        if (!g_hiddenSheet && g_read_label && from) g_read_label(from, name, sizeof name);
        g_title = name[0] && name[0] != ' ' && _stricmp(name, g_table.say("Empty").c_str()) ? name : g_table.name(item); // au coffre, l'etiquette du jeu est « Vide »
        say("TITRE %08X « %s », texte direct %016llX", from, name, (unsigned long long)page::peek<uint64_t>(g_view.root + page::kName + 8));
        if (from) g_name_label = from;
    }
    g_conceal.open(g_eyes);
    g_panel.too_big = g_hiddenSheet && g_conceal.active ? +[](const roue::Wheel& w, const memoire::Set& set) { return g_conceal.too_big(w, set); } : nullptr;
    const auto all = montage::parts(montage::inventory(p), g_wheel.gun);
    tell_effects(all);
    read_worn(all);
    if (g_hiddenSheet) { g_notes=false; g_mods.clear(); g_state_at=0; }
    else { check_notes(); read_chips(); }
    arme3d::Parts fitted;
    for (const auto& s : g_wheel.spots) fitted[s.slot] = s.on;
    if (g_wheel.workshop) for (const auto& r : all) if (r.fitted() && std::any_of(std::begin(regles::kBases), std::end(regles::kBases), [&](const regles::Base& b) { return b.part == r.item(); })) fitted[r.slot()] = r.item();
    g_gun3d.car = {};
    if (g_trunk_screen && arme3d::g_setup.on)
        g_gun3d.car = open_trunk_near(p, arme3d::vec(0x6C660BB25792A0F9, {p.a, p.b, 1}));
    g_gun3d.open(p, g_wheel.gun, g_wheel.weapon, g_worn, fitted);
    return g_on = true;
}

// La langue, relue a chaque ouverture de la page : un traducteur voit son fichier sans relancer le jeu
modfiles::Files g_files;
void speak() {
    static std::string told;
    std::string code = settings::text(g_ini, "General", "Language");
    uint32_t number = 0;
    if (!langue::plain(code) || !_stricmp(code.c_str(), "auto")) {
        uint64_t out[2] = {};
        if (native(langue::kGame, nullptr, 0, out)) number = (uint32_t)out[0];
        code = langue::of_game(number, langue::of_windows(GetUserDefaultUILanguage()));
    }
    int count = 0;
    std::string used = "en";
    g_table.words.clear();
    for (const std::string& c : langue::files(code)) {
        FILE* w = _wfopen(g_files.language(c).c_str(), L"r");
        if (!w) continue;
        count = g_table.speak(w); fclose(w); used = c;
        break;
    }
    dessin::g_font = langue::wide(used) ? 0 : 2;
    const std::string now = code + ", jeu " + std::to_string(number) + " : " + (count ? used + ", " + std::to_string(count) + " textes" : std::string("textes en anglais"));
    if (now != told) say("LANGUE %s", now.c_str()), told = now;
}
// ViceHook hides its whole layer as soon as one tick asks for nothing, and needs several frames to paint it again. So while the page is
// open, no tick may end without its drawings, whatever made the loop skip its turn.
struct Layer {
    LONG width = 0, height = 0; bool drawn = false; const char* why = ""; int told = 0;
    uint64_t last = 0, opened = 0;
    int page = -1; uint32_t ticks = 0; double spent = 0, drawing = 0; // the mod's own time per frame, told once per page shown
    static double clock() { // microseconds
        static const double unit = [] { LARGE_INTEGER f; QueryPerformanceFrequency(&f); return 1e6 / (double)f.QuadPart; }();
        LARGE_INTEGER t; QueryPerformanceCounter(&t); return (double)t.QuadPart * unit;
    }
    double woke = clock();
    void tell() {
        if (ticks > 30) say("COUT page %d : %.0f us par image, dont dessin %.0f, sur %u images", page + 1, spent / ticks, drawing / ticks, ticks);
        ticks = 0; spent = drawing = 0;
    }
    void draw(LONG w, LONG h) { width = w; height = h; const double from = clock(); draw_choice(w, h); drawing += clock() - from; drawn = true; }
    void wait() {
        const uint64_t now = GetTickCount64();
        if (!g_on) last = opened = 0;
        else {
            if (!opened) opened = now;
            if (!drawn && height > 0) {
                draw_choice(width, height);
                if (told < 60) ++told, say("START AFFICHAGE tour sans dessin, comble (%s), %llu ms apres l'ouverture", why, (unsigned long long)(now - opened));
            }
            if (last && now - last > 34 && told < 60) ++told, say("START AFFICHAGE tour long de %llu ms, %llu ms apres l'ouverture", (unsigned long long)(now - last), (unsigned long long)(now - opened));
            last = now;
        }
        drawn = false; why = "";
        if (const int shown = g_on ? g_wheel.page : -1; shown != page) { tell(); page = shown; }
        else if (page >= 0) spent += clock() - woke, ++ticks;
        g_wait(0);
        woke = clock();
    }
};
// LimitWheelTo60FPS (off by default): the wait runs on the game's script thread, so it holds the whole game at about 60 FPS while the wheel is
// open. It hid the flicker of older hosts; the Layer above, with a current VISE, removes its cause.
void script() {
    g_wait(2000);
    if (!montage::start(native, [](const char* t) { say("START %s", t); }, g_image)) return;
    if (!page::start(montage::g_base)) { say("START wheel: incompatible UI code"); return; }
    const bool all = tenue::install_raw();
    say("SOURIS : lecture brute %s", all ? "filtree pour tous" : tenue::install_wheel(GetModuleHandleW(nullptr)) ? "filtree pour Vodka seul" : "introuvable, seul le guet garde la molette");
    if (!arme3d::scalable()) say("ARME3D : code du jeu different, arme cachee par les obstacles proches");
    if (!arme3d::start()) say("ARME3D : code du jeu different, pas d'arme au centre");
    say("PRET %u armes dans la table", (unsigned)g_table.places.size());
    speak();
    g_wheel.table = &g_table;
    g_ready = true;
    if (HANDLE h = CreateThread(nullptr, 0, watch, nullptr, 0, nullptr)) CloseHandle(h);
    bool was[touches::kActions] = {}, refused = false, seen_modify = false;
    qmw::WheelPointer pointer;
    int wheel_was = 0, rewrites = 0, lines = 0;
    uint64_t refill = 0, looked = 0;
    CadenceRoue cadence;
    Layer layer;
    for (;; layer.wait()) {
        read_pad();
        if (g_controller.state.lost && g_on && !any(touches::tenir)) {
            give_back("manette deconnectee", false);
            continue;
        }
        HWND window;
        const uint64_t now = GetTickCount64();
#ifdef QMW_TRACE_PAD
        trace_pad(now);
#endif
        g_gun3d.step(now);
        const montage::Ped p = g_wheel.busy() || g_on || any(touches::tenir) ? me() : montage::Ped{};
        if (g_on && (!(p.a | p.b) || montage::native_true(0x7736AFC7CCE82124, p, true))) { give_back("joueur mort ou absent"); continue; }
        if (!g_on) g_gun3d.close(any(touches::tenir)); // jamais d'arme laissee dans le monde, quelle que soit la sortie
        if (g_wheel.busy()) {
            g_wheel.step(p, now);
            if (!g_wheel.busy()) say("MONTAGE %s %s", g_wheel.job.state == montage::Job::done ? "fini" : "en echec :", g_wheel.job.why);
            if (g_wheel.job.state == montage::Job::failed && g_wheel.job.slot && !g_done.empty()) g_done.pop_back(); // pas montee : le modele tenu ne la montre pas non plus
        }
        static uint64_t used_at = 0; // vingt secondes sans la page : nos images quittent la memoire
        if (g_on || g_warmed) used_at = now, g_warmed = false; else if (used_at && now - used_at > 20000) { used_at = 0; slot_icons::drop(); if (icones::drop()) say("ICONES rendues"); }
        // Tab lache : la roue du jeu se ferme ; rien n'est lu en dehors
        if (!g_on && (!any(touches::tenir) || !front(window))) {
            InterlockedExchange(&g_watch, 0); refused = seen_modify = g_have = false;
            if (g_mine) { if (g_view.find()) mode(0); g_mine = false; } // jamais laisse ouvert
            if (waiting()) {
                if (!any(touches::tenir) && !g_wheel.busy()) if (const montage::Ped m = me(); m.a | m.b) run(m, now);
                if (g_lamp_at) g_lamp_at = std::max(g_lamp_at, now + 800);
                continue;
            }
            if (g_lamp_at && now > g_lamp_at && !any(touches::tenir)) { // le jeu a-t-il vraiment allume ou eteint la lampe ?
                g_lamp_at = 0;
                const montage::Ped m = me();
                const int is = lamp_on(m, g_lamp_gun);
                if (is >= 0 && is != (int)g_lamp_want) montage::invoke_native(0xF293FF178DF6CD4B, gun_object(m, g_lamp_gun), g_lamp_want);
                say("LAMPE voulue %d, lue %d, ensuite %d", g_lamp_want, is, lamp_on(m, g_lamp_gun));
            }
            if (now - looked > 1000 && !g_wheel.busy() && front(window)) { // l'arme en main, a retenir pour la roue
                looked = now;
                montage::Record r;
                if (const montage::Ped me_ = me(); (me_.a | me_.b) && montage::in_hand(me_, r)) g_seen[r.item()] = r.guid();
            }
            continue;
        }
        if (!g_view.find()) { if (g_on) { g_on = false; let_go(); g_gun3d.close(any(touches::tenir)); g_panel.close(); InterlockedExchange(&g_listen, 0); commit(); g_wheel.close(); say("ROUE DISPARUE"); } continue; }
        static int g_items_step = 0; // le clic droit du jeu, qui ouvre OBJETS dans la roue normale : redonne une fois la page rendue
        if (g_items_at && now >= g_items_at) {
            DWORD owner = 0; GetWindowThreadProcessId(GetForegroundWindow(), &owner);
            const bool ok = (g_items_pad || owner == GetCurrentProcessId()) && any(touches::tenir); // jamais un clic dans une autre fenetre
            // Le jeu voit parfois lui-meme l'appui d'origine quand la page est rendue (essai de 23 h 52 : OBJETS, puis retour aussitot). On attend donc
            // que le bouton soit relache, on regarde l'onglet, et l'appui n'est redonne que si le jeu est encore sur les armes.
            static uint64_t up_at = 0;
            if (g_items_step == 0) {
                if (g_items_new) g_items_new = false, up_at = 0;
                const bool still = g_items_pad ? g_pad.down(manette::RB) : down(VK_RBUTTON);
                if (still) up_at = 0; else if (!up_at) up_at = now;
                if (ok && !g_view.modify() && !page::peek<uint8_t>(g_view.root + page::kTabWeapon)) { say("OBJETS ouvert par l'appui du joueur"); g_items_at = 0; continue; }
                if (ok && now - g_items_at < 3000 && (!up_at || now - up_at < 250)) continue;
            }
            INPUT i{}; i.type = INPUT_MOUSE;
            if (g_items_step == 0 && (!ok || g_view.modify())) { if (!ok || now - g_items_at > 3000) say("OBJETS abandonne, mode %d", g_view.modify()), g_items_at = 0; }
            else if (g_items_pad) { // la manette : RB cache, puis donne comme enfonce
                if (g_items_step == 0) rejoue::ask(rejoue::hidden), g_items_step = 1, g_items_at = now + 90;
                else if (g_items_step == 1) rejoue::ask(rejoue::pressed), g_items_step = 2, g_items_at = now + 120;
                else if (g_items_step == 2) rejoue::ask(rejoue::none), g_items_step = 3, g_items_at = now + 500;
                else { say("OBJETS demande a la manette, onglet armes %d, mode %d", page::peek<uint8_t>(g_view.root + page::kTabWeapon), g_view.modify()); g_items_step = 0; g_items_at = 0; }
            }
            else if (g_items_step == 0) { i.mi.dwFlags = MOUSEEVENTF_RIGHTUP; SendInput(1, &i, sizeof i); g_items_step = 1; g_items_at = now + 60; }
            else if (g_items_step == 1) { i.mi.dwFlags = MOUSEEVENTF_RIGHTDOWN; if (ok) SendInput(1, &i, sizeof i); g_items_step = ok ? 2 : 0; g_items_at = ok ? now + 80 : 0; }
            else if (g_items_step == 2) { i.mi.dwFlags = MOUSEEVENTF_RIGHTUP; SendInput(1, &i, sizeof i); g_items_step = 3; g_items_at = now + 500; } // toujours relache
            else { say("OBJETS demande, onglet armes %d, mode %d", page::peek<uint8_t>(g_view.root + page::kTabWeapon), g_view.modify()); g_items_step = 0; g_items_at = 0; }
        }
        // The key is held but the game has not opened its wheel (just after the trunk, for instance): nothing to pace, read or write.
        if (!g_on && page::closed()) { refused = seen_modify = g_have = false; continue; }
        if (g_optionsRoue.stabiliser && page::peek<uint8_t>(g_view.root + page::kTabWeapon) && any(touches::tenir) && front(window)){
            cadence.image();
            // Revalider les cartes mobiles du jeu apres l'attente.
            if(!g_view.find()){layer.why="cartes deplacees";continue;}
        }
        const bool modify = g_view.modify();
        if (!modify) { give_back("fin de Personnaliser"); refused = seen_modify = false; InterlockedExchange(&g_watch, 0);
            if (page::peek<uint8_t>(g_view.root + page::kTabWeapon)) { // la roue normale, a rendre plus tard
                const bool shut = page::kept_shut(page::screen_id(), g_trunk_only); // ni icones en memoire, ni invite, ni ouverture par le mod
                if (!shut) g_warmed = true; // decoded before the page needs them; dropped twenty seconds after the wheel closes
                if (!shut && slot_icons::warm(3, g_wheel.all_parts && page::screen_id() == page::kTrunkScreen)) icones::ready();
                g_have = true;
                for (int i = 0; i < 8; ++i) g_have &= page::copy(g_view.card[i], g_normal[i].b, page::kSize);
                g_category = page::peek<uint32_t>(g_view.root + page::kCategory);
                g_name_label = page::peek<uint32_t>(g_view.root + page::kName);
                static bool blank = false; if (!blank) blank = true, say("ETIQUETTE blanche : %d", g_label(kBlank, " ")); // posee d'avance : le jeu la lit avec un peu de retard
                static int focus = -1; static uint64_t picture = 0; static uint32_t weapon = 0; static bool prompt = false;
                static uint64_t held = 0; static bool fired = false;
                const int f = page::peek<int>(g_view.root + page::kFocus);
                const uint64_t pic = f >= 0 && f < 8 ? page::peek<uint64_t>(g_view.card[f] + page::kPicture) : 0;
                if (f != focus || pic != picture) {
                    focus = f; picture = pic; weapon = weapon_of(pic); held = 0;
                    static int told = 0;
                    if (told++ < 40) say("  roue normale, carte %d, arme %08X, invites %d %d", f, weapon, page::peek<uint8_t>(g_view.root + page::kBackPrompt), page::peek<uint8_t>(g_view.root + page::kModifyPrompt));
                }
                const uint8_t want = weapon != 0 && !shut;
                if (want ? !page::peek<uint8_t>(g_view.root + page::kModifyPrompt) : prompt) page::put(g_view.root + page::kModifyPrompt, &want, 1, tell), prompt = want;
                VhMouse m{sizeof m}; g_mouse(&m);
                const bool click = any(touches::ouvrir) || ((m.buttons & 1) && has(touches::ouvrir, VK_LBUTTON));
                if (!click) held = 0, fired = false;
                else if (!held) held = now;
                // The game opens it by itself after about 0.7 s, and changes all its prompts at once. Doing it first left the old prompts beside
                // the new one for a few frames: only step in when the game clearly has not.
                else if (weapon && !shut && !fired && now - held > page::hold_to_open(page::screen_id())) {
                    const uint8_t none = 0;
                    fired = true; page::put(g_view.root + page::kModifyPrompt, &none, 1, tell); prompt = false;
                    mode(1); say("START ouverture par le mod, %llu ms d'appui", (unsigned long long)(now - held));
                }
            }
            continue;
        }
        if (!g_on) {
            if (refused || g_wheel.busy()) continue; // un montage commence va au bout avant que la page relise l'arme
            if (!seen_modify) { seen_modify = true; continue; } // une image de plus : le jeu finit d'ecrire ses cartes
            if (!(p.a | p.b) || !take(p)) { refused = true; if (g_mine) mode(0); continue; }
            g_keys.load(g_ini, layout()); speak();
            InterlockedExchange(&g_dx, 0); InterlockedExchange(&g_dy, 0); InterlockedExchange(&g_watch, 1);
            pointer = {}; rewrites = 0; refill = 0;
            wheel_was = 0; InterlockedExchange(&tenue::g_wheel_turn, 0);
            for (bool& b : was) b = true;
            { const uint32_t none = 0; page::put(g_view.root + page::kCategory, &none, 4, tell); page::put(g_view.root + page::kName, &none, 4, tell); } // rouverte au coffre, l'etiquette est deja la blanche mais l'ecran garde l'ancien nom : ecrite deux fois, il la relit
            say("PAGE ouverte, %d champs ecrits", show());
            say("START page ouverte par %s", g_mine ? "le mod" : "le jeu");
            RECT first{};
            if (front(window) && GetClientRect(window, &first)) layer.draw(first.right, first.bottom); // with the cards, not one tick later
            continue;
        }
        RECT rc{};
        if (!front(window) || !any(touches::tenir)) { give_back("touche lachee"); continue; }
        // Si le jeu change de sous-ecran sans sortir du mode, fermer avant toute nouvelle selection.
        if (g_trunk_screen && page::screen_id() != page::kTrunkScreen) {
            give_back("sortie inventaire coffre"); refused = true; continue;
        }
        tenue::take_aim();
        tenue::take_wheel(); // tant que la page est ouverte, la molette ne va qu'a elle
        GetClientRect(window, &rc);
        static bool reported = false;
        if (!reported) {
            say("START mouse enabled=%d sensitivity=%d%% client=%ldx%ld", int(g_keys.mouse), g_keys.mouseSensitivity, rc.right, rc.bottom);
            reported = true;
        }
        if (InterlockedCompareExchange(&g_first_state, 2, 1) == 1)
            say("START mouse move to %ld,%ld from %ld,%ld, game sees %ld,%ld", g_first.hook.x, g_first.hook.y,
                g_first.physical.x, g_first.physical.y, g_first.seen.x, g_first.seen.y);
        // Drain deltas even when disabled so reopening the page cannot replay old motion.
        const LONG dx = InterlockedExchange(&g_dx, 0), dy = InterlockedExchange(&g_dy, 0);
        const int hover = g_wheel.hover;
        bool keyboardHeld = false;
        int wheel_key = 0;
        for (const int vk : g_keys.of[touches::tenir]) if (vk < 0x100) {
            keyboardHeld |= down(vk);
            if (!wheel_key) wheel_key = vk;
        }
        if (keyboardHeld) g_keys.on_pad = false;
        if (g_panel.open()) {
            pointer = {};
            // Presets use vertical scrolling, not the radial selection sensitivity.
            const float scroll = float(dy) / std::max<LONG>(rc.bottom, 1);
            g_panel.mouse(g_keys.on_pad ? 0 : std::clamp(scroll, -.1f, .1f));
        } else {
            pointer.step(float(dx), float(dy), g_pad.x, g_pad.y, keyboardHeld,
                         g_keys.mouse, g_keys.mouseSensitivity);
            if (pointer.active()) {
                if (pointer.stick || dx || dy) g_keys.on_pad = pointer.stick;
                aim(pointer.x, pointer.y);
            }
        }
        if (hover != g_wheel.hover && hover >= 0 && hover < (int)g_wheel.spots.size()) g_wheel.spots[hover].want(g_wheel.spots[hover].kept); // seulement regardee : oubliee
        bool taken[touches::kActions] = {}; // nos touches a nous : sinon le jeu les recoit aussi
        for (const int a : {touches::precedent, touches::suivant, touches::valider, touches::derniere, touches::preset1, touches::preset2, touches::preset3, touches::page}) taken[a] = keep_from_game(a);
        static bool linger = false; // tant qu'une touche du panneau est tenue, elle reste hors du jeu, panneau ferme ou non
        const bool writing = g_panel.state == prereglages::naming;
        if (g_panel.open() || linger) {
            taken[touches::fermer] = keep_from_game(touches::fermer);
            linger = taken[touches::fermer];
            static bool wrote = false; // un nom : tout le clavier sauf la touche qui tient la roue
            if (writing) wrote = true;
            for (int vk = 8; g_block && g_heard && vk < 256; ++vk) {
                if (manette::is(vk)) continue;
                if (vk != VK_ESCAPE && vk != VK_RETURN && !wrote) continue;
                if (has(touches::tenir, vk) || vk == VK_SHIFT || vk == VK_LSHIFT || vk == VK_RSHIFT || vk == VK_CAPITAL) continue;
                g_block(vk); linger |= g_pressed[vk] != 0;
            }
            if (!writing && !linger) wrote = false;
        }
        g_panel.pad = g_keys.on_pad;
        static bool pad_linger = false; // panneau ouvert : fleches, A et B restent a lui, jusqu'a ce qu'ils soient relaches
        const bool pad_nav = g_pad.down(manette::A) || g_pad.down(manette::B) || g_pad.down(manette::Up) || g_pad.down(manette::Down) || g_pad.down(manette::Left) || g_pad.down(manette::Right);
        pad_linger = g_panel.open() || (pad_linger && pad_nav);
        if (pad_linger) sony::block();
        if (pad_linger && g_block_input) g_block_input(2); // VH_BLOCK_PAD_NAV
        static uint32_t pad_was = 0;
        const uint32_t pad_new = g_pad.held & ~pad_was; pad_was = g_pad.held;
        const auto pressed = [&](int b) { return (pad_new >> (b - manette::A) & 1) != 0; };
        VhMouse m{sizeof m};
        g_mouse(&m);
        int turn = 0;
        wheel_was += InterlockedExchange(&tenue::g_wheel_turn, 0);
        for (; wheel_was >= 120; wheel_was -= 120) ++turn;
        for (; wheel_was <= -120; wheel_was += 120) --turn;
        bool hit[touches::kActions];
        for (int i = 0; i < touches::kActions; ++i) {
            const bool d = any(i) || ((m.buttons & 1) && has(i, VK_LBUTTON)) || ((m.buttons & 2) && has(i, VK_RBUTTON)) || taken[i];
            hit[i] = (d && !was[i]) || (!g_panel.open() && ((turn > 0 && has(i, touches::kWheelUp)) || (turn < 0 && has(i, touches::kWheelDown))));
            was[i] = d;
        }
        bool ours = hover != g_wheel.hover;
        const auto after = [&](prereglages::Panel::Done done) { // ce que le panneau vient de faire
            using P = prereglages::Panel;
            if (done == P::saved || done == P::renamed) say("PREREGLAGE %d %s, fichier %d", g_panel.n + 1, done == P::saved ? "enregistre" : "renomme", g_memory.save());
            if (done == P::loaded || done == P::partly) say("PREREGLAGE %d charge%s", g_panel.n + 1, done == P::partly ? " en partie" : "");
            if (done == P::nothing && g_panel.state == prereglages::problem) for (const auto& x : g_panel.missing) say("PREREGLAGE %d, %08X impossible, raison %d, avec %08X", g_panel.n + 1, x.part, x.why, x.base);
            if (done == P::saved) notice("Preset saved", now, g_panel.n + 1);
            if (done == P::loaded) notice("Preset loaded", now, g_panel.n + 1);
            if (done == P::partly) notice("Preset loaded, parts missing", now, g_panel.n + 1);
            if (done == P::renamed) notice("Preset renamed", now, g_panel.n + 1);
            ours = true;
        };
        if (writing) { // le nom, lettre par lettre ; aucune touche de la page ne compte pendant ce temps
            while (g_letter_out < g_letter_in && g_panel.state == prereglages::naming) {
                const Letter l = g_letters[g_letter_out++ & 31];
                if (l.key == VK_RETURN) after(g_panel.named(g_memory, g_wheel));
                else if (l.key == VK_ESCAPE) g_panel.back(g_memory, g_wheel);
                else if (l.key == VK_BACK) g_panel.type(8);
                else if (!has(touches::tenir, (int)l.key)) {
                    BYTE keys[256] = {}; if (l.shift) keys[VK_SHIFT] = 0x80;
                    wchar_t c[8]; const int got = ToUnicodeEx(l.key, l.scan, keys, c, 8, 4, layout()); // 4 : sans toucher aux accents en attente
                    for (int i = 0; i < got; ++i) g_panel.type(c[i]);
                }
            }
            for (bool& b : hit) b = false;
        } else if (g_panel.open() && g_keys.on_pad) { // a la manette : gauche et droite le prereglage, haut et bas le choix, A valide, B revient
            if (g_panel.state == prereglages::menu && (pressed(manette::Left) || pressed(manette::Right)))
                g_panel.show(g_memory, g_wheel, (g_panel.n + (pressed(manette::Right) ? 1 : memoire::kPresets - 1)) % memoire::kPresets), ours = true;
            else if (pressed(manette::Up)) g_panel.turn(-1);
            else if (pressed(manette::Down)) g_panel.turn(1);
            else if (hit[touches::valider]) after(g_panel.accept(g_memory, g_wheel));
            else if (hit[touches::preset1]) after(g_panel.again(g_memory, g_wheel));
            else if (pressed(manette::B)) g_panel.back(g_memory, g_wheel), ours = true;
            for (bool& b : hit) b = false;
        } else if (g_panel.open()) {
            for (int i = 0; i < memoire::kPresets; ++i) if (hit[touches::preset1 + i]) {
                if (i == g_panel.n) after(g_panel.again(g_memory, g_wheel)); // deux fois la meme touche : charge
                else g_panel.show(g_memory, g_wheel, i), ours = true;
                break;
            }
            if (g_panel.open()) {
                if (turn) g_panel.turn(-turn); // la molette parcourt le menu, meme sans etre une touche des pieces
                if (hit[touches::piece_avant]) g_panel.turn(-1);
                if (hit[touches::piece_apres]) g_panel.turn(1);
                if (hit[touches::valider]) after(g_panel.accept(g_memory, g_wheel));
                else if (hit[touches::fermer]) g_panel.back(g_memory, g_wheel), ours = true;
            }
            for (bool& b : hit) b = false;
        } else for (int i = 0; i < memoire::kPresets; ++i) { // maintenir la touche propose le chargement
            constexpr uint64_t kHold = 350;
            static uint64_t since = 0;
            if (g_wheel.unique) break;
            if (hit[touches::preset1 + i]) g_hold = i, since = now;
            if (g_hold != i) continue;
            g_hold_part = std::min(1.f, (float)(now - since) / kHold);
            if (!was[touches::preset1 + i]) { g_hold = -1; continue; }
            if (now - since < kHold) continue;
            g_hold = -1;
            for (auto& s : g_wheel.spots) s.want(s.kept); // une piece seulement regardee est oubliee
            g_panel.show(g_memory, g_wheel, i); say("PREREGLAGE %d ouvert", i + 1); ours = true;
            break;
        }
        const bool named = g_panel.state == prereglages::naming;
        if (named && !g_listen) g_letter_out = g_letter_in;
        InterlockedExchange(&g_listen, named);
        { // le nom s'ecrit sans tenir la touche de la roue
            const bool really = keyboardHeld;
            const bool moved = InterlockedExchange(&g_typed, 0) || turn || dx || dy || g_pad.moved;
            const bool was_kept = g_keeper.keep, kept = tenue::ready() && wheel_key && g_keeper.step(named, g_panel.open(), really, moved, now);
            if (kept) tenue::hold(wheel_key); else tenue::drop();
            if (kept != was_kept) say("TOUCHE de la roue %s", kept ? "gardee tenue" : really ? "rendue au clavier" : "lachee");
        }
        { // l'etat du silencieux et de la lampe, tel que le jeu le tient sur la carte de l'arme
            static uint8_t seen[12] = {}; uint8_t b[12] = {}; page::copy(g_view.card[g_focus] + 0x60, b, 12);
            if (memcmp(seen, b, 12)) { memcpy(seen, b, 12); char t[40]; for (int i = 0; i < 12; ++i) snprintf(t + 3 * i, 4, "%02X ", b[i]); const int k = g_wheel.muzzle(); say("DRAPEAUX 60 a 6B : %s, bouche %08X", t, k < 0 ? 0u : g_wheel.spots[k].on); }
        }
        // R, lampe et retour : touches du jeu, sur la carte de l'arme
        if (hit[touches::silencieux] || hit[touches::lampe] || hit[touches::fermer]) {
            uint8_t b[12] = {}; page::copy(g_view.card[g_focus] + 0x60, b, 12);
            say("TOUCHE du jeu, silencieux %d lampe %d, carte du jeu %d, drapeaux %02X %02X %02X %02X %02X %02X %02X %02X", hit[touches::silencieux], hit[touches::lampe],
                page::peek<int>(g_view.root + page::kFocus), b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7]);
        }
        if (hit[touches::lampe]) g_lamp_touched = true;
        { // + et - du pave numerique : la force de l'eclairage de l'arme 3D, gardee dans les reglages
            static bool held[2] = {}; const bool now_[2] = {down(VK_ADD), down(VK_SUBTRACT)};
            auto& a = arme3d::g_setup;
            for (int i = 0; i < 2; ++i) if (now_[i] && !held[i] && a.on && a.light && !g_panel.open()) {
                const int percent = std::clamp((int)std::lround(a.glow * 100) + (i ? -5 : 5), 5, 1000);
                a.glow = percent / 100.f;
                char t[12]; snprintf(t, sizeof t, "%d", percent);
                settings::set(g_ini, "Preview", "LightStrength", t); kerosene::refresh("Preview", "LightStrength");
                notice("Preview light, %", now, percent); arme3d::Preview::tell_light();
            }
            held[0] = now_[0]; held[1] = now_[1];
        }
        if (hit[touches::objets] && !(hit[touches::page] && g_wheel.full())) { // clic droit : l'onglet OBJETS du jeu, par sa propre touche, une fois la page rendue
            if (!g_mine) mode(0);
            give_back("onglet OBJETS"); refused = true; g_items_at = now + 200; g_items_pad = g_keys.on_pad; g_items_new = true; continue;
        }
        if (hit[touches::fermer] && g_mine) { give_back("retour"); continue; }
        static uint32_t buttons = 0;
        if (m.buttons != buttons) { if (m.buttons & ~buttons) say("CLIC %u, carte %d", m.buttons, g_wheel.hover); buttons = m.buttons; }
        static int focus_was = -1;
        if (const int got = page::peek<int>(g_view.root + page::kFocus); got != focus_was) say("CARTE du jeu %d (arme %d)", focus_was = got, g_focus);
        const int slot_step = int(hit[touches::suivant]) - int(hit[touches::precedent]);
        if (slot_step && !g_panel.open() && g_wheel.cycle_slot(slot_step)) {
            pointer = {}; // discard the previous mouse direction after a keyboard step
            ours = true;
        }
        if (hit[touches::page] && g_wheel.full() && !g_panel.open() && g_wheel.has_page(!g_wheel.page)) {
            if (g_wheel.hover >= 0) { auto& s = g_wheel.spots[g_wheel.hover]; s.want(s.kept); } // seulement regardee : oubliee
            g_wheel.page = !g_wheel.page; g_wheel.hover = first_open();
            pointer = {}; ours = true;
            say("PAGE %d", g_wheel.page + 1);
        }
        if (hit[touches::piece_avant]) g_wheel.scroll(-1), ours = true;
        if (hit[touches::piece_apres]) g_wheel.scroll(1), ours = true;
        if (hit[touches::valider] && g_wheel.hover >= 0) {
            roue::Spot& s = g_wheel.spots[g_wheel.hover];
            std::string why;
            if (s.pick < s.choices.size() && s.kept != s.choices[s.pick] && g_hiddenSheet && g_conceal.refuses(g_wheel, s, s.choices[s.pick], why))
                g_notice = why, g_notice_until = now + 3000, say("REFUS arme cachee, %08X : %s", s.choices[s.pick], why.c_str());
            else if (g_wheel.full()) { if (s.pick < s.choices.size() && s.kept != s.choices[s.pick]) pick_part(g_wheel.hover, s.choices[s.pick], now), ours = true; }
            else if (s.pick < s.choices.size() && s.kept != s.choices[s.pick]) say("RETENU %s : %08X -> %08X", roue::kKindName[s.kind], s.kept, s.choices[s.pick]), s.kept = s.choices[s.pick], g_wheel.agree(s), ours = true;
        }
        if (hit[touches::derniere]) {
            const uint32_t before = g_wheel.hover >= 0 ? g_wheel.spots[g_wheel.hover].kept : 0;
            const bool done = memoire::back(g_memory, g_wheel);
            std::string why;
            if (done && g_wheel.full()) { // passe par la meme porte qu'un choix : ce qu'il entraine suit
                roue::Spot& s = g_wheel.spots[g_wheel.hover];
                const uint32_t part = s.kept; memoire::keep(s, before);
                pick_part(g_wheel.hover, part, now);
            }
            if (done && g_hiddenSheet) {
                roue::Spot& s = g_wheel.spots[g_wheel.hover];
                if (const uint32_t item = s.kept; g_conceal.refuses(g_wheel, s, item, why)) {
                    memoire::keep(s, before); g_notice = why; g_notice_until = now + 3000; ours = true;
                    say("REFUS arme cachee, %08X : %s", item, why.c_str());
                }
            }
            say("PIECE D'AVANT %s : %d", g_wheel.hover >= 0 ? roue::kKindName[g_wheel.spots[g_wheel.hover].kind] : "", done);
            if (!why.empty()) ours = true;
            else if (done) g_wheel.agree(g_wheel.spots[g_wheel.hover]), ours = true; else notice("No previous part", now);
        }
        // R est une touche du jeu dans ce mode : on relit l'arme un peu apres
        if (hit[touches::silencieux]) refill = now + 600;
        if (refill && now > refill && !g_wheel.busy()) {
            refill = 0;
            montage::Record r;
            const int keep = g_wheel.hover;
            std::vector<std::pair<uint32_t, uint32_t>> chosen; // les choix des autres emplacements restent
            for (const auto& s : g_wheel.spots) if (s.kept != s.on && s.kind != 2) chosen.push_back({s.slot, s.kept});
            if (montage::read(montage::inventory(p), g_wheel.gun, r) && g_wheel.show(p, r)) {
                g_wheel.hover = keep>=0 && keep<(int)g_wheel.spots.size()?keep:first_open(); settle(); say("ARME relue");
                for (const auto& [slot, part] : chosen) for (auto& s : g_wheel.spots) if (s.slot == slot) s.kept = part, s.want(part);
                read_worn(montage::parts(montage::inventory(p), g_wheel.gun)); follow_notes();
            } else { give_back("arme perdue", false); continue; }
            ours = true;
        }
        if (!g_wheel.open) { give_back("arme changee", false); refused = true; continue; }
        const int f = page::peek<int>(g_view.root + page::kFocus);
        g_plan.update();
        const bool stowed = g_stowed = page::peek<uint8_t>(g_view.card[g_focus] + 0x68) && !page::peek<uint8_t>(g_view.card[g_focus] + 0x69); // silencieux range par R : le jeu le tient la
        for (int i = 0; i < (int)g_wheel.spots.size(); ++i) {
            const roue::Spot& s = g_wheel.spots[i];
            const uint32_t part = shown_in(s);
            g_gun3d.choose(s.slot, stowed && s.kind == 2 && part == s.on && g_wheel.is_suppressor(part) ? 0 : part);
        } // la piece regardee, comme les barres de la fiche
        if (g_wheel.workshop) { // et le garde-main qu'elle demande
            static std::map<uint32_t, uint32_t> put; static montage::Guid of;
            if (!(of == g_wheel.gun)) put.clear(), of = g_wheel.gun;
            for (const auto& [slot, previousPart] : put) g_gun3d.choose(slot, previousPart);
            put.clear();
            for (const auto& b : g_wheel.swaps([](const roue::Spot& s) { return &s - g_wheel.spots.data() == g_wheel.hover ? looked_at(s) : kept_of(s); })) put[b.slot] = b.was, g_gun3d.choose(b.slot, b.part);
        }
        g_gun3d.silenced = g_gun3d.sighted = false;
        for (const auto& s : g_wheel.spots) if (const auto it = g_gun3d.shown.find(s.slot); it != g_gun3d.shown.end() && it->second) {
            if (s.kind == 2) g_gun3d.silenced = g_wheel.is_suppressor(it->second);
            if (s.kind == 0) g_gun3d.sighted = true;
        }
        const int n = show();
        show_notes();
        layer.draw(rc.right, rc.bottom);
        if (n && !ours && ++rewrites < 40) say("REECRIT par le jeu : %d champs, carte du jeu %d", n, f);
        if (ours && lines++ < 200) say("  carte %d, %s, choix %u/%u, %d champs", seat(g_wheel.hover), roue::kKindName[g_wheel.spots[g_wheel.hover].kind],
            (unsigned)g_wheel.spots[g_wheel.hover].pick + 1, (unsigned)g_wheel.spots[g_wheel.hover].choices.size(), n);
    }
}
// ---- la page de Kerosene (kerosene_page.hpp)
std::vector<kerosene::Row> menu_rows() { // les armes et leur adaptateur, par ordre alphabetique, dans la page « Optics per gun »
    std::vector<kerosene::Row> all, guns;
    for (const auto& m : regles::kMounts) if (const auto it = g_table.names.find(m.gun); it != g_table.names.end())
        guns.push_back({kerosene::Kind::list, "OpticMounts", it->second.c_str(), it->second.c_str(), "", menu::kWhere, 0, 1, 1, "%d", m.shop ? "shop" : "field"});
    std::sort(guns.begin(), guns.end(), [](const auto& a, const auto& b) { return _stricmp(a.label, b.label) < 0; });
    for (const auto& r : menu::kRows) {
        all.push_back(r);
        if (r.kind == kerosene::Kind::page && !strcmp(r.label, "Optics per gun")) all.insert(all.end(), guns.begin(), guns.end());
    }
    return all;
}
const kerosene::Host kKerosene = {"devilflippy.quickmountwheel", "Quick Mount Wheel", "1.2.0", g_ini, [](const std::string& t) { return g_table.say(t); }, menu_rows,
    [](const char* section, const char*, const std::string& typed) { return touches::known(typed, !strcmp(section, "Controller")); },
    [](const char*, const char*) { if (!g_on && !g_wheel.busy()) load_options(), g_keys.load(g_ini, layout()); }}; // page ouverte : relus a la prochaine ouverture
} // namespace
KEROSENE_ADDON_MANIFEST("devilflippy.quickmountwheel", "Quick Mount Wheel", "1.2.0", 1);
extern "C" KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_info(KeroseneAddonInfoV1* out) { return kerosene::info(out, kKerosene); }
extern "C" KEROSENE_EXPORT int32_t KEROSENE_CALL kerosene_addon_init(const KeroseneApiV1* api) {
    if (!g_init || !g_call) return KEROSENE_ERROR; // le mod lui-meme n'a pas pu demarrer
    speak();
    return kerosene::start(api, kKerosene);
}
extern "C" KEROSENE_EXPORT void KEROSENE_CALL kerosene_addon_shutdown(void) { kerosene::stop(); }

// VISE detects dynamically bound ViceHook HUD clients by this optional
// callback (cf54652c). DllMain still registers the script once for loaders
// without callbacks. Do not call natives or register a second script here.
extern "C" __declspec(dllexport) void ViceHookOnLoad() {
    OutputDebugStringA("QuickMountWheel: ViceHookOnLoad received.\n");
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID) {
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(self);
    wchar_t path[MAX_PATH + 32];
    const DWORD n = GetModuleFileNameW(self, path, MAX_PATH);
    wchar_t* dot = n && n < MAX_PATH ? wcsrchr(path, L'.') : nullptr;
    if (!dot) return TRUE;
    g_files.init(path);
    icones::g_folder = g_files.oldBase;
    g_log = _wfopen((g_files.base+L".log").c_str(), L"w");
    g_memory.path = g_files.presets();
    if (FILE* f = _wfopen(g_memory.path.c_str(), L"r")) { g_memory.load(f); fclose(f); }
    const auto config = g_files.config();
    BOOL lost = FALSE;
    if (WideCharToMultiByte(CP_ACP, 0, config.c_str(), -1, g_ini, sizeof g_ini, nullptr, &lost) <= 0 || lost) g_ini[0] = 0; // les touches d'origine alors
    if (g_ini[0] && settings::upgrade(g_ini, config, g_files.model(), L"1.2.0")) say("REGLAGES d'une ancienne version repris, l'ancien fichier est garde a cote");
    g_keys.load(g_ini, GetKeyboardLayout(0));
    load_options();
    FILE* f = _wfopen(g_files.table().c_str(), L"r");
    const bool ok = f && g_table.load(f);
    if (f) fclose(f);
    if (!ok) { say("table des emplacements absente : pas de roue"); return TRUE; }
    const hote::Api from(path);
    g_image.bind(from, from.provider == hote::Provider::bridge);
    say("ViceHook : %s, QuickMountWheel 1.2.0, getGameBase=%s", from.name(), g_image.getBase ? "available" : "missing");
    void (*add)(HMODULE, void (*)()) = nullptr;
    if (!from(add, "scriptRegister") || !from(g_wait, "scriptWait") || !from(g_init, "nativeInit") || !from(g_push, "nativePush64") ||
        !from(g_call, "nativeCall") || !from(g_mouse, "getMouseState") || !from(g_label, "textLabelSet") ||
        !from(dessin::g_poly, "drawPoly") || !from(dessin::g_text, "drawTextFont") || !hote::bindWidth(from, dessin::g_width)) { say("ViceHook absent ou trop ancien : pas de page"); return TRUE; }
    from(g_read_label, "textLabelGet");
    tenue::swap(GetModuleHandleW(nullptr), "XInputGetState", (void*)&rejoue::get, (void**)&rejoue::g_get);
    void (*listen)(void (*)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL)) = nullptr;
    if (from(g_block, "blockGameKey") && from(listen, "keyboardHandlerRegister")) listen(on_key); else g_block = nullptr;
    g_panel.free = tenue::install(GetModuleHandleW(nullptr)); say("TOUCHE de la roue : %s", g_panel.free ? "peut etre gardee tenue" : "lecture du jeu introuvable, il faudra la tenir");
    g_controller.bind(from);
    g_controller.sony.observed = sony::read;
    from(g_block_input, "blockGameInput");
    say("MANETTE PlayStation : lectures de Vodka %s", sony::install(GetModuleHandleW(nullptr)) ? "suivies" : "introuvables");
    say("MANETTE : %s, ViceHook %s", g_controller.enabled ? "active" : "inactive", g_controller.readHost ? "pret" : "absent");
    from(icones::g_create, "createTexture"); from(icones::g_draw, "drawImage"); from(icones::g_preload, "preloadTextures"); from(icones::g_release, "releaseTexture");

    dessin::g_words = &g_table;
    add(self, script);
    return TRUE;
}

// Under Cover Carry 1.1.0 and older hold the game at 60 FPS in the wheel unless this says that the wheel takes care of the pace. Always
// true, so that LimitWheelTo60FPS alone decides, here, when both mods are installed.
extern "C" __declspec(dllexport) BOOL QmwPacesWheel() {
    return g_ready;
}

// The parts chosen for this gun and not fitted yet, as { slot, part } pairs: Under Cover Carry judges the gun with them.
extern "C" __declspec(dllexport) int QmwPendingParts(const montage::Guid* gun, uint32_t* pairs, int most) {
    int n = 0;
    if (gun && pairs) for (const Order& o : g_orders) if (o.gun == *gun && n < most) pairs[2 * n] = o.slot, pairs[2 * n + 1] = o.part, ++n;
    return n;
}
