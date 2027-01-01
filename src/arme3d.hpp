// L'arme en 3D au centre de la page, comme chez l'armurier : un seul objet, cree a l'ouverture, supprime a la fermeture.
// Une piece change : l'ancienne est retiree, la nouvelle ajoutee, rien d'autre n'est recharge. Rien n'attend : step() une fois par image.
// Tache de creation du jeu, poignee forte et place des donnees : ViceHook, src/spawn.cpp (ACDevkit, licence MIT). Appels releves chez l'armurier.
#pragma once
#include <intrin.h>
#include <algorithm>
#include <cmath>
#include <map>
#include "montage.hpp"
#include "recul.hpp"

namespace arme3d {
using montage::peek;
struct Setup { bool on = true, mask = true, bare = false; uint32_t sheet = 0; // bare, sheet : essai seulement (aucun effet touche ; creation par la fiche de l'armurier)
    float size = .32f, turn = .20f, up = .085f, far_most = 2.6f; // place() seulement
    int zone = 4, backdrop = 1, spare = 7; bool light = true, back = true; float glow = 1, glow_day = 1, fill = .98f, ratio = 16 / 9.f; } g_setup; // zone 1 : a droite, au-dessus de la fiche ; 2 : a gauche ; 3 : tout le haut a droite, du E de la carte du haut au bord ; 4 : a gauche, en grand, sous la carte des mires. backdrop 1 : flou d'origine de la roue, 2 : fond sombre de l'armurier, 0 : sans effet
constexpr uint64_t kTask = 0x5A67CA801EB43EC7;
constexpr uint32_t kPin = 0x0381A110, kUnpin = 0x0205D410;
inline bool g_ok = false;
inline int g_tls = -1;
inline bool bytes(uint64_t at, void* to, size_t n) { SIZE_T got = 0; return at >= 0x10000 && ReadProcessMemory(GetCurrentProcess(), (void*)at, to, n, &got) && got == n; }
inline bool start() {
    constexpr uint8_t pin[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x38, 0x48, 0x89, 0xD7},
                      unpin[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x83, 0x39, 0x00};
    uint8_t now[16];
    return g_ok = bytes(montage::g_base + kPin, now, 16) && !memcmp(now, pin, 16) && bytes(montage::g_base + kUnpin, now, 16) && !memcmp(now, unpin, 16);
}
inline bool in_game(uint64_t p) { return p > montage::g_base && p < montage::g_base + 0xB06D000; }
inline uint64_t block(int slot) { return peek<uint64_t>(__readgsqword(0x58) + slot * 8ull); }
inline uint64_t program_of(uint64_t f, uint64_t context) { __try { return ((uint64_t (*)(uint64_t))f)(context); } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; } }
inline uint64_t program_at(int slot) {
    const uint64_t b = block(slot), context = b ? peek<uint64_t>(b + 0x1478) : 0, table = context ? peek<uint64_t>(context) : 0;
    const uint64_t f = in_game(table) ? peek<uint64_t>(table + 0x20) : 0;
    const uint64_t p = in_game(f) ? program_of(f, context) : 0;
    const uint32_t n = p ? peek<uint32_t>(p + 0x144) : 0;
    return n && n <= 64 && peek<uint64_t>(p + 0x148) ? p : 0;
}
inline uint64_t program() {
    if (g_tls >= 0) if (const uint64_t p = program_at(g_tls)) return p;
    for (int i = 0; i < 128; ++i) if (const uint64_t p = program_at(i)) { g_tls = i; return p; }
    return 0;
}
inline uint32_t token() { // le numero de ce genre de tache dans notre script, cherche une seule fois
    static uint64_t known = 0; static uint32_t found = 0;
    const uint64_t p = program();
    if (p && p == known) return found;
    const uint64_t list = p ? peek<uint64_t>(p + 0x148) : 0;
    const uint32_t n = p ? peek<uint32_t>(p + 0x144) : 0;
    static uint8_t part[136 * 512];
    for (uint32_t i = 0; i < n && i < 64; ++i) {
        const uint64_t module = peek<uint64_t>(list + i * 24ull), rows = module ? peek<uint64_t>(module + 0x30) : 0;
        const uint32_t first = peek<uint32_t>(list + i * 24ull + 16), end = peek<uint32_t>(list + i * 24ull + 20);
        if (!rows || end <= first || end - first > 200000) continue;
        for (uint32_t at = first; at < end; at += 512) {
            const uint32_t count = std::min(512u, end - at);
            if (!bytes(rows + (at - first) * 136ull, part, count * 136ull)) break;
            for (uint32_t k = 0; k < count; ++k) if (!memcmp(part + k * 136 + 16, &kTask, 8)) { known = p; return found = at + k; }
        }
    }
    return 0;
}
inline bool hold(uint32_t rva, void* holder, void* task) { __try { ((void (*)(void*, void*))(montage::g_base + rva))(holder, task); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
inline uint64_t held(uint32_t handle) { // le ramasse-miettes deplace la tache : a relire a chaque image
    const uint64_t b = g_tls >= 0 ? block(g_tls) : 0, heap = b ? peek<uint64_t>(b + 0x1470) : 0, slots = heap ? peek<uint64_t>(heap + 0x1610) : 0;
    const uint32_t step = heap ? peek<uint32_t>(heap + 0x161C) : 0;
    return slots && step >= 8 && step <= 0x1000 ? peek<uint64_t>(slots + ((handle >> 4) & 0xFFFFFF) * (uint64_t)step) & 0x00FFFFFFFFFFFFFF : 0;
}

struct Vec { float x = 0, y = 0, z = 0; };
inline uint64_t pair(float a, float b) { uint64_t v; float f[2] = {a, b}; memcpy(&v, f, 8); return v; }
inline float number(uint64_t v) { float f; memcpy(&f, &v, 4); return f; }
inline void call(uint64_t id, std::initializer_list<uint64_t> a, uint64_t out[2] = nullptr) { uint64_t r[2] = {}; montage::g_call(id, a.begin(), (int)a.size(), r); if (out) out[0] = r[0], out[1] = r[1]; }
inline Vec vec(uint64_t id, std::initializer_list<uint64_t> a) { uint64_t r[2] = {}; call(id, a, r); float f[4]; memcpy(f, r, 16); return {f[0], f[1], f[2]}; }
inline void add_to(uint64_t a, uint64_t b, const std::vector<uint32_t>& items, uint64_t out[2]) { // la liste de script du jeu : nombre, taille d'un element, puis les empreintes
    if (items.empty()) return;
    alignas(16) uint8_t list[0x28 + 64 * 4] = {};
    const uint64_t table = montage::g_base + 0xABC4750;
    const uint32_t n = (uint32_t)std::min<size_t>(items.size(), 64), size = 4, flags = 0x21;
    memcpy(list, &table, 8); memcpy(list + 8, &n, 4); memcpy(list + 12, &n, 4); memcpy(list + 16, &size, 4); memcpy(list + 24, &flags, 4);
    memcpy(list + 0x28, items.data(), n * 4);
    call(0x7EB4D8252084C7E1, {a, b, (uint64_t)list}, out);
}

// Ou poser l'arme : devant la camera, assez loin pour qu'elle tienne au centre. Angles en radians, ordre 2 (ZXY).
struct Place { Vec at, turn; };
inline Place place(Vec eye, Vec look, float fov, float length, const Setup& s) {
    const float half = std::tan((fov > 3.2f ? fov * .0174532925f : fov) / 2);
    const float d = std::clamp(length * std::cos(s.turn) / (2 * half * s.size), .45f, s.far_most);
    const float sx = std::sin(look.x), cx = std::cos(look.x), sz = std::sin(look.z), cz = std::cos(look.z), u = s.up * 2 * half * d;
    // avant (-sz cx, cz cx, sx), haut (sz sx, -cz sx, cx)
    return {{eye.x - sz * cx * d + sz * sx * u, eye.y + cz * cx * d - cz * sx * u, eye.z + sx * d + cx * u}, {look.x, look.y, look.z + s.turn}};
}
// La zone de l'ecran, en hauteurs d'image depuis le centre (y vers le haut), mesuree sur la capture annotee de DevilFlippy ; collee au bord sur un ecran large.
struct Zone { float x, y, w, h, mid = 9; }; // mid : la hauteur preferee du milieu de l'arme, tant qu'elle tient (9 : le milieu de la zone)
inline Zone zone_of(const Setup& s) {
    if (s.zone == 4) { constexpr float right = .1146f, high = .094f; const float left = -s.ratio / 2 + .007f, low = -.4965f; // contour rouge de DevilFlippy : jusqu'en bas a gauche, derriere les soins ; a droite, au-dessus du chargeur, il n'y a que le canon
        return {(left + right) / 2, (low + high) / 2, right - left, high - low, -.048f}; }
    if (s.zone == 3) { constexpr float left = .140f, low = .226f, high = .494f; const float right = s.ratio / 2 - .010f; return {(left + right) / 2, (low + high) / 2, right - left, high - low}; }
    return s.zone == 1 ? Zone{s.ratio / 2 - .261f, .120f, .470f, .290f} : Zone{-s.ratio / 2 + .285f, .011f, .550f, .385f}; }
// Pose l'arme pour que sa boite, vue par la camera, remplisse la zone sans en sortir.
inline Place fit(Vec eye, Vec look, float fov, Vec low, Vec high, const Zone& z, float fill, float turn, float* seen = nullptr) {
    const float half = std::tan((fov > 3.2f ? fov * .0174532925f : fov) / 2);
    const float sx = std::sin(look.x), cx = std::cos(look.x), sz = std::sin(look.z), cz = std::cos(look.z);
    const Vec right{cz, sz, 0}, ahead{-sz * cx, cz * cx, sx}, up{sz * sx, -cz * sx, cx};
    const float yaw = look.z + turn - std::atan(z.x * 2 * half); // de face pour l'oeil, meme sur le cote
    const float s2 = std::sin(yaw), c2 = std::cos(yaw), want = z.mid > 5 ? z.y : z.mid, tilt = look.x + std::atan(want * 2 * half), st = std::sin(tilt), ct = std::cos(tilt); // de face aussi en hauteur
    const Vec ax{c2, s2, 0}, ay{-s2 * ct, c2 * ct, st}, az{s2 * st, -c2 * st, ct};
    const auto dot = [](Vec a, Vec b) { return a.x * b.x + a.y * b.y + a.z * b.z; };
    float d = 1.5f, X = z.x * 2 * half * d, Z = want * 2 * half * d;
    for (int turn_ = 0; turn_ < 16; ++turn_) {
        float l = 1e9f, r = -1e9f, b = 1e9f, t = -1e9f;
        for (int i = 0; i < 8; ++i) {
            const float px = i & 1 ? high.x : low.x, py = i & 2 ? high.y : low.y, pz = i & 4 ? high.z : low.z;
            const Vec v{ax.x * px + ay.x * py + az.x * pz, ax.y * px + ay.y * py + az.y * pz, ax.z * px + ay.z * py + az.z * pz};
            const float deep = std::max(.15f, d + dot(v, ahead)) * 2 * half, x = (X + dot(v, right)) / deep, y = (Z + dot(v, up)) / deep;
            l = std::min(l, x); r = std::max(r, x); b = std::min(b, y); t = std::max(t, y);
        }
        if (seen) seen[0] = l, seen[1] = r, seen[2] = b, seen[3] = t;
        const float k = std::max((r - l) / (z.w * fill), (t - b) / (z.h * fill));
        const float was = d; d = std::clamp(d * k, .22f, 6.f);
        X = X * d / was + (z.x - (l + r) / 2) * 2 * half * d; Z = Z * d / was + (std::clamp(want, z.y - std::max(0.f, z.h * fill - (t - b) / k) / 2, z.y + std::max(0.f, z.h * fill - (t - b) / k) / 2) - (b + t) / 2) * 2 * half * d;
    }
    return {{eye.x + ahead.x * d + right.x * X + up.x * Z, eye.y + ahead.y * d + right.y * X + up.y * Z, eye.z + ahead.z * d + right.z * X + up.z * Z}, {tilt, look.y, yaw}};
}
// La boite visee : celle que le jeu mesure sur l'objet si elle est credible, jamais plus petite que le modele nu ; ce qu'il ne compte pas est ajoute d'apres les pieces montees.
struct Box { Vec low, high; };
inline Box box_of(Box model, Box real, bool silenced, bool sighted) {
    const float x = model.high.x - model.low.x;
    const bool sane = real.high.x - real.low.x > .05f && real.high.x - real.low.x < 2.5f && real.high.z > real.low.z && real.high.z - real.low.z < 1.f && real.low.x > model.low.x - .5f && real.high.x < model.high.x + .6f;
    Box b = model;
    if (sane) b.low = {std::min(b.low.x, real.low.x), std::min(b.low.y, real.low.y), std::min(b.low.z, real.low.z)}, b.high = {std::max(b.high.x, real.high.x), std::max(b.high.y, real.high.y), std::max(b.high.z, real.high.z)};
    if (sane) return b; // la mesure compte bien les pieces (essai de 12 h 53)
    if (silenced) b.high.x = model.high.x + std::min(.18f, x * .22f);
    if (sighted) b.high.z = model.high.z + std::min(.04f, x * .05f);
    return b;
}
using Parts = std::map<uint32_t, uint32_t>; // emplacement -> piece, 0 : vide
// Ce qu'il faut encore changer ; une seule difference a la fois
inline bool next(const Parts& shown, const Parts& want, uint32_t& slot, uint32_t& off, uint32_t& on) {
    for (const auto& [s, part] : want) {
        const auto it = shown.find(s);
        const uint32_t now = it == shown.end() ? 0 : it->second;
        if (now != part) { slot = s; off = now; on = part; return true; }
    }
    return false;
}

// Les effets d'ecran du jeu sont des fiches (data.rpf no 38, 642 piles de 336 octets ; +9C nombre et +A0 adresse des flous de 176 octets).
// Le flou de l'armurier est le seul des 357 a epargner les entites masquees : +14 = 1, +A4 = 4, +AC = 1. Meme reglage pose sur celui de la roue,
// en memoire seulement et le temps de la page. Les trois ensemble enlevent tout le flou (essai du 26/12, 12 h 32) : how 1 a 6 en essaient une partie
// (1 : +A4, 2 : +14, 4 : +AC ; 3, 5, 6 : deux a la fois) ; 7 la fiche entiere de l'armurier, sans son fond sombre ; 8 et 9 la meme avec la force de la roue.
// Rien n'est ecrit si la fiche n'est pas exactement celle attendue.
struct WheelBlur {
    uint8_t* flou = nullptr; uint8_t before[176] = {};
    static uint32_t& w(uint8_t* p, int at) { return *(uint32_t*)(p + at); }
    static bool known(uint8_t* e) { return w(e, 0) == 1 && w(e, 4) == 2 && w(e, 8) == 0x3F800000 && w(e, 0x10) == 3 && w(e, 0x40) == 0x40A00000 && w(e, 0x44) == 0x41200000 && w(e, 0x94) == 0x41C80000; }
    static uint8_t* find(uint64_t base, uint32_t effect) { // comme 28DFD70 : table de hachage {empreinte, rang}, articles de 48 octets
        const uint32_t n = *(uint32_t*)(base + 0xAB76128);
        const uint8_t* keys = *(uint8_t**)(base + 0xAB76130); uint8_t* items = *(uint8_t**)(base + 0xAB76118);
        if (!n || (n & (n - 1)) || n > 65536 || !keys || !items) return nullptr;
        for (uint32_t i = 0, k = effect & (n - 1); i < n; ++i, k = (k + 1) & (n - 1)) {
            const uint32_t key = *(uint32_t*)(keys + k * 8);
            if (!key) return nullptr;
            if (key == effect) return *(uint8_t**)(items + (uint64_t)*(uint32_t*)(keys + k * 8 + 4) * 48);
        }
        return nullptr;
    }
    const char* spare(bool yes, uint64_t base, int how) {
        __try {
            if (!yes) {
                if (flou) memcpy(flou, before, sizeof before);
                flou = nullptr;
                return "remis";
            }
            uint8_t* pile = find(base, 0x9BE663D3);
            if (!pile) return "fiche introuvable";
            if (w(pile, 0) != 0x9BE663D3 || w(pile, 0x9C) != 1) return "pile inconnue";
            uint8_t* e = *(uint8_t**)(pile + 0xA0);
            if (!e || !known(e)) return "flou inconnu";
            if (w(e, 0x14) || w(e, 0xA4) || w(e, 0xAC) != 0x100) return "reglage inattendu";
            if (how >= 7) {
                uint8_t* shop = find(base, 0x6F9D18D6);
                if (!shop || w(shop, 0) != 0x6F9D18D6 || w(shop, 0x9C) != 1) return "pile de l'armurier inconnue";
                uint8_t* s = *(uint8_t**)(shop + 0xA0);
                if (!s || w(s, 0) != 1 || w(s, 4) != 1 || w(s, 0x14) != 1 || w(s, 0xA4) != 4 || w(s, 0xAC) != 1) return "flou de l'armurier inconnu";
                memcpy(before, e, sizeof before); flou = e; memcpy(e, s, sizeof before);
                if (how == 8) for (const int at : {0x40, 0x44}) w(e, at) = w(before, at);
                if (how == 9) for (const int at : {0x78, 0x84, 0x90, 0x94}) w(e, at) = w(before, at);
                return "arme epargnee, fiche de l'armurier";
            }
            memcpy(before, e, sizeof before); flou = e;
            if (how & 1) w(e, 0xA4) = 4;
            if (how & 2) w(e, 0x14) = 1;
            if (how & 4) w(e, 0xAC) = 0x101;
            return "arme epargnee";
        } __except (EXCEPTION_EXECUTE_HANDLER) { flou = nullptr; return "lecture refusee"; }
    }
} inline g_blur;

// Le jeu regle son exposition comme un appareil photo : de jour, une lampe de nuit ne se voit plus, meme dix fois plus forte (captures du 01/01/2027,
// 3 h 06 a 3 h 08). La force suit donc l'heure du jeu. kDay est une estimation, a caler avec les valeurs choisies en jeu.
constexpr float kDay = 1000;
inline float daylight(float hour) { // 0 la nuit, 1 le jour, progressif a l'aube et au crepuscule
    const float t = std::clamp(std::min((hour - 5.5f) / 2, (20.5f - hour) / 2), 0.f, 1.f);
    return t * t * (3 - 2 * t);
}
inline float lamp_power(float hour, float night, float day) { const float d = daylight(hour); return std::pow(night, 1 - d) * std::pow(kDay * day, d); }
inline float hour_now() { uint64_t h[2] = {}, m[2] = {}; call(0x3D4E6E6637D30DF7, {}, h); call(0x47DC2440B1E9DDCE, {}, m); return (float)(int)(uint32_t)h[0] + (float)(int)(uint32_t)m[0] / 60; }
inline int (*g_cycle)(uint32_t, float*) = nullptr; // timecycleVarGet de ViceHook, s'il existe : releve seulement
struct View { Vec eye, look; float fov = 50; };
struct Preview {
    enum State { none, planned, asked, ready } state = none;
    int ask_in = 0, show_in = 0; // en images : la creation et l'apparition, retardees pour ne pas se voir
    alignas(16) uint64_t holder[4] = {}, object[2] = {};
    Parts shown, want;
    std::vector<uint32_t> base; // toutes les pieces portees, canon compris
    uint32_t weapon = 0;
    uint64_t since = 0;
    bool wanted = false, failed = false;
    Box model{{-.32f, -.04f, -.12f}, {.52f, .04f, .13f}}, real, now_box = model; // le modele nu, la mesure du jeu, la boite utilisee (elle glisse vers la bonne)
    bool silenced = false, sighted = false; // le silencieux et la lunette actuellement montres
    uint64_t measure_at = 0;
    uint64_t gone[2] = {}, gone_at = 0;
    int changes = 0;
    uint64_t check = 0;
    montage::Ped owner; montage::Guid copy_of; // l'objet est la copie de l'exemplaire porte, pieces comprises (vu a l'essai 8)

    montage::Ped car; bool car_hidden = false; // au coffre, en vue de pres : la voiture passait devant le bout de l'arme (captures de DevilFlippy, 27/12, 15 h 16)
    bool veiled = false; // le corps du joueur cache tant que l'arme est montree : de pres, il passait devant elle (capture de DevilFlippy, 27/12)
    void veil(bool on) {
        const auto shown_ = [](montage::Ped e) { uint64_t r[2] = {}; call(0x805BFB3500369134, {e.a, e.b}, r); return (r[0] & 0xFF) != 0; };
        const auto show_ = [](montage::Ped e, bool yes) { call(0x37B27ED0E86B4B03, {e.a, e.b, yes}); };
        if (!on) {
            if (veiled) show_(owner, true), montage::say("ARME3D corps du joueur rendu");
            if (car_hidden) call(0xB88626548BB4610B, {car.a, car.b}), montage::say("ARME3D voiture rendue");
            veiled = car_hidden = false; return;
        }
        const bool body = !veiled && (owner.a | owner.b), boot = !car_hidden && (car.a | car.b);
        if (!body && !boot) return;
        const Vec eye = view().eye, gun = here().at;
        const auto far_ = [&](Vec v) { return std::sqrt((v.x - eye.x) * (v.x - eye.x) + (v.y - eye.y) * (v.y - eye.y)); };
        const auto of = [&](montage::Ped e) { return far_(vec(0x6C660BB25792A0F9, {e.a, e.b, 1})); };
        if (body && of(owner) < far_(gun) + .6f && shown_(owner)) show_(owner, false), veiled = true, montage::say("ARME3D corps cache");
        if (boot && of(car) < far_(gun) + 3 && shown_(car)) call(0xE2618458F20896D4, {car.a, car.b, 0, 0}), car_hidden = true, montage::say("ARME3D voiture cachee, a %.1f", of(car)); // transparente et non cachee : cachee, le jeu ferme son coffre et la page avec (essai de 16 h 01) ; l'arriere est a deux metres et demi du milieu
    }
    // La camera de la page, quand un obstacle est plus proche que l'arme. Elle suit celle du jeu, decalee de by ; rendue avec l'arme.
    View seen_from, base_view; Vec base_body, by; int cam = 0, cam_age = 0; bool cam_bad = false; uint64_t look_at = 0;
    static View view_of(uint64_t at, uint64_t turn, uint64_t field) { uint64_t f[2] = {}; View v{vec(at, {}), vec(turn, {2})}; call(field, {}, f); v.fov = number(f[0]); return v; }
    static View final_view() { return view_of(0x13D4BE90ACAD1FDA, 0x7A22D9359FD97A42, 0xE1AF7095FB508868); }
    static bool same(const View& a, const View& b, float far_, float turn) {
        const float yaw = std::remainder(a.look.z - b.look.z, 6.2831853f);
        return std::hypot(a.eye.x - b.eye.x, a.eye.y - b.eye.y, a.eye.z - b.eye.z) < far_ && std::fabs(yaw) < turn && std::fabs(a.look.x - b.look.x) < turn && std::fabs(a.fov - b.fov) < 2;
    }
    View view() const { return cam ? seen_from : final_view(); }
    // Longueur libre de a vers b ; decor, vehicules, corps et objets, sans le joueur. Une reponse illisible compte comme libre : la camera ne bouge pas.
    float ray(Vec a, Vec b) const {
        const float all = std::hypot(b.x - a.x, b.y - a.y, b.z - a.z);
        uint64_t h[2] = {}, done[2] = {};
        alignas(16) uint64_t hit[2] = {}, what[2] = {}; alignas(16) float end[4] = {}, normal[4] = {};
        call(0x5CE1AA79C886F927, {pair(a.x, a.y), pair(a.z, 0), pair(b.x, b.y), pair(b.z, 0), 1 | 2 | 4 | 8 | 16 | 256, owner.a, owner.b, 7}, h);
        if (!(uint32_t)h[0]) return all;
        call(0xAEF704E212175383, {(uint32_t)h[0], (uint64_t)hit, (uint64_t)end, (uint64_t)normal, (uint64_t)what, 0}, done);
        static bool told = false;
        if (!told && (hit[0] & 0xFF)) told = true, montage::say("ARME3D premier rayon : reponse %08X, point a %.2f sur %.2f", (uint32_t)done[0], std::hypot(end[0] - a.x, end[1] - a.y, end[2] - a.z), all);
        if (!(hit[0] & 0xFF)) return all;
        const float d = std::hypot(end[0] - a.x, end[1] - a.y, end[2] - a.z), rest = std::hypot(b.x - end[0], b.y - end[1], b.z - end[2]);
        return std::fabs(d + rest - all) < .02f ? d : all; // le point doit etre sur le rayon
    }
    void drop_cam() {
        if (!cam) return;
        call(0x1B6BD1B0CCD7EE98, {0, 0, 0, 1, 0, 0}); call(0x9EC7FF3778D6A435, {(uint64_t)cam, 0}); call(0x2802AEBAB1981F49, {(uint64_t)cam, 0});
        cam = 0; montage::say("ARME3D camera rendue");
    }
    void step_back(uint64_t now) {
        if (!g_setup.back || cam_bad) return;
        // A la premiere personne, la camera « gameplay » du jeu n'est pas celle qu'il dessine (essai du 01/01/2027, 3 h : jamais de recul).
        // On part donc de la camera dessinee, relevee avant de prendre la main ; elle ne tourne pas dans la roue et suit ensuite le joueur.
        const Vec body = vec(0x6C660BB25792A0F9, {owner.a, owner.b, 1});
        if (!cam) base_view = final_view(), base_body = body;
        View game = base_view;
        game.eye = {game.eye.x + body.x - base_body.x, game.eye.y + body.y - base_body.y, game.eye.z + body.z - base_body.z};
        const auto frame = recul::axes(game.look);
        if (cam) {
            if (++cam_age == 5) { // le jeu la montre-t-il vraiment ?
                const View f = final_view(); const bool good = same(f, seen_from, .4f, .15f);
                montage::say("ARME3D camera %s : voulue %.2f %.2f %.2f, vue %.2f %.2f %.2f, angles %.3f %.3f et %.3f %.3f, champ %.1f et %.1f", good ? "bonne" : "refusee", seen_from.eye.x, seen_from.eye.y, seen_from.eye.z,
                    f.eye.x, f.eye.y, f.eye.z, seen_from.look.x, seen_from.look.z, f.look.x, f.look.z, seen_from.fov, f.fov);
                if (!good) { drop_cam(); cam_bad = true; return; }
            }
            aim(game, frame);
        }
        if (now < look_at) return;
        look_at = now + 500;
        uint64_t in[2] = {}; call(0xE2DA35F466854298, {owner.a, owner.b, 0, 0, 0}, in);
        if (in[0] & 0xFF) { drop_cam(); return; } // en voiture, la camera du jeu reste la bonne
        const Zone z = zone_of(g_setup);
        const float two = 2 * std::tan((game.fov > 3.2f ? game.fov * .0174532925f : game.fov) / 2);
        const recul::Window w{(z.x - z.w / 2) * two, (z.x + z.w / 2) * two, (z.y - z.h / 2) * two, (z.y + z.h / 2) * two};
        const Place p = fit(game.eye, game.look, game.fov, now_box.low, now_box.high, z, g_setup.fill, g_setup.turn);
        const float need = (p.at.x - game.eye.x) * frame.ahead.x + (p.at.y - game.eye.y) * frame.ahead.y + (p.at.z - game.eye.z) * frame.ahead.z
            + std::max(std::fabs(now_box.low.x), std::fabs(now_box.high.x)) * std::fabs(std::sin(p.turn.z - game.look.z)) + .06f;
        const auto free_ = [&](Vec a, Vec b) { return ray(a, b); };
        if (cam && recul::open_depth(seen_from.eye, frame, w, need, free_) >= need - .03f) return; // toujours degagee
        Vec to; float depth;
        if (!recul::search(game.eye, frame, w, need, free_, to, depth)) {
            if (depth < need - .01f) { look_at = now + 1500; montage::say("ARME3D a l'etroit : %.2f libre pour %.2f, aucun recul possible", depth, need); }
            else drop_cam();
            return;
        }
        by = to;
        montage::say("ARME3D recul droite %.2f avant %.2f haut %.2f : %.2f libre pour %.2f", by.x, by.y, by.z, depth, need);
        if (!cam) {
            uint64_t r[2] = {}; call(0x15B993B9A8320786, {0x19286A9, 0}, r); // DEFAULT_SCRIPTED_CAMERA
            cam = (int)(uint32_t)r[0]; cam_age = 0;
            if (!cam || cam == -1) { cam = 0; cam_bad = true; montage::say("ARME3D camera non creee"); return; }
            aim(game, frame);
            call(0x9EC7FF3778D6A435, {(uint64_t)cam, 1}); call(0x1B6BD1B0CCD7EE98, {1, 0, 0, 1, 0, 0});
        } else aim(game, frame);
    }
    void aim(const View& game, const recul::Axes<Vec>& frame) {
        seen_from = {recul::along(game.eye, frame, by), game.look, game.fov};
        uint32_t f; memcpy(&f, &game.fov, 4);
        call(0x611B6219061182BE, {(uint64_t)cam, pair(seen_from.eye.x, seen_from.eye.y), pair(seen_from.eye.z, 0), 0});
        call(0xF52878E69C20597E, {(uint64_t)cam, pair(game.look.x, game.look.y), pair(game.look.z, 0), 2, 0});
        call(0x77262BD6D89991A6, {(uint64_t)cam, f});
    }
    static void tell_light() { // de quoi regler la lumiere d'apres l'exposition du jeu plutot que l'heure
        uint64_t a[2] = {}, b[2] = {}; call(0x60C3ABAF41CD75E1, {}, a); call(0xA1522E40CA1C2973, {}, b); // deux nombres sans nom connu, parmi les fonctions graphiques
        float e = -999; if (g_cycle) g_cycle(0xE23A8279, &e); // postfx_exposure
        const float hour = hour_now();
        montage::say("ARME3D eclairage : heure %.2f, nuit %.0f %%, jour %.0f %%, force %.2f ; exposition du cycle %.3f, nombres %.4f et %.4f", hour, g_setup.glow * 100, g_setup.glow_day * 100, lamp_power(hour, g_setup.glow, g_setup.glow_day), e, number(a[0]), number(b[0]));
    }
    bool idle() const { return state == none; }
    void open(montage::Ped ped, montage::Guid guid, uint32_t gun, const std::vector<uint32_t>& all, const Parts& fitted) {
        if (!g_ok || !g_setup.on || failed || state != none) {
            montage::say("ARME3D pas demandee : code %d, reglage %d, echec avant %d, etat %d", g_ok, g_setup.on, failed, (int)state);
            return;
        }
        owner = ped; copy_of = guid; weapon = gun; base = all; shown = want = fitted; changes = 0;
        // Creating the gun stalls the game's picture for a moment: let the wheel show its new cards first, or ours are drawn over the old ones.
        state = planned; ask_in = 4;
    }
    void ask() {
        const uint32_t kind = token();
        if (!kind) { montage::say("ARME3D : genre de tache introuvable"); failed = true; return; }
        const Place p = inside(); // d'abord dans le corps du joueur, voir move()
        uint64_t r[2] = {}, cells[20] = {owner.a, owner.b, 0, 0, 0, copy_of.a, copy_of.b, 0, pair(p.at.x, p.at.y), pair(p.at.z, 0), 0, 0, 0x100000000, 0, 0, 0, 0, 0, 0, kind};
        if (g_setup.sheet) cells[0] = cells[1] = cells[5] = cells[6] = 0, cells[2] = (uint64_t)g_setup.sheet << 32;
        if (!montage::g_call(0x369B62E9F091CA37, cells, 20, r) || r[0] < 0x10000) { montage::say("ARME3D : creation refusee"); failed = true; return; }
        memset(holder, 0, sizeof holder);
        if (!hold(kPin, holder, (void*)r[0]) || !(uint32_t)holder[0]) { montage::say("ARME3D : tache non tenue"); failed = true; return; }
        state = asked; wanted = true; since = GetTickCount64();
        montage::say("ARME3D demandee, tache %08X", (uint32_t)holder[0]);
    }
    void close(bool wheel_stays) { // une creation en cours va au bout, puis l'objet est supprime
        wanted = false;
        if (state == planned) state = none; // rien n'a encore ete demande
        if (state != ready) return;
        blur(wheel_stays);
        remove();
    }
    void choose(uint32_t slot, uint32_t part) { want[slot] = part; } // la piece retenue

    void step(uint64_t now) {
        if (gone_at && now >= gone_at) { // le jeu l'a-t-il vraiment enlevee ?
            uint64_t r[2] = {}; call(0xD1F0E9882BD42914, {gone[0], gone[1]}, r);
            montage::say("ARME3D apres suppression : %s", r[0] & 0xFF ? "ENCORE LA" : "partie"); gone_at = 0;
        }
        if (state == none) return;
        if (state == planned) {
            if (--ask_in <= 0) { state = none; ask(); }
            return;
        }
        if (state == asked) {
            const uint64_t at = held((uint32_t)holder[0]);
            uint64_t q[8];
            const bool seen = at && bytes(at, q, sizeof q);
            if (!seen || ((q[2] >> 16) & 0xFF) < 5) {
                if (now - since < 2500 || failed) return;
                // En retard : la lacher maintenant abimerait la memoire du jeu (ViceHook). Elle reste suivie, sera rendue des qu'elle finit, et son
                // arme supprimee. Aucune autre n'est demandee ensuite : il n'y en a donc jamais plus d'une.
                montage::say("ARME3D sans reponse, tache lue %d, etat %d", seen, seen ? (int)((q[2] >> 16) & 0xFF) : -1);
                wanted = false; failed = true;
                return;
            }
            const bool good = ((q[2] >> 16) & 0xFF) == 5 && !q[4];
            hold(kUnpin, holder, nullptr); // seulement une fois finie
            if (failed) montage::say("ARME3D en retard rendue");
            if (!good || !(q[5] | q[6])) { montage::say("ARME3D : refusee par le jeu"); state = none; failed = true; return; }
            object[0] = q[5]; object[1] = q[6]; state = ready;
            if (!wanted) { remove(); return; } // jamais sortie du flou : rien a defaire
            dress(now);
            return;
        }
        { // une piece par image
            uint32_t slot, off, on;
            if (next(shown, want, slot, off, on)) {
                uint64_t r[2] = {}, a[2] = {};
                if (off) call(0x097C22FBD51D88D4, {object[0], object[1], off}, r);
                if (on) add({on}, a);
                shown[slot] = on; ++changes; measure_at = now + 60;
                montage::say("ARME3D piece %08X : %08X retiree %d, %08X ajoutee %d", slot, off, (int)(r[0] & 0xFF), on, (int)(a[0] & 0xFF));
            }
        }
        if (measure_at && now >= measure_at) measure_at = 0, measure();
        glide(false);
        if (show_in) --show_in;
        if (!show_in) step_back(now);
        move();
        if (!show_in) veil(true); // in the same frame as the gun takes its place
        if (!g_setup.bare) keep_clear(now);
        if (check && now >= check) { // le jeu l'a-t-il vraiment posee et montree ?
            check = 0; tell_light();
            const uint64_t a = object[0], b = object[1];
            const Vec at = vec(0x6C660BB25792A0F9, {a, b, 1}), turn = vec(0x3CD34B701F635079, {a, b, 2});
            const auto ask_ = [&](uint64_t id) { uint64_t r[2] = {}; call(id, {a, b}, r); return (int)(uint32_t)r[0]; };
            montage::say("ARME3D relue %.2f %.2f %.2f, angles %.3f %.3f %.3f, visible %d, a l'ecran %d, cachee %d, opacite %d", at.x, at.y, at.z, turn.x, turn.y, turn.z,
                ask_(0x805BFB3500369134) & 0xFF, ask_(0x272487E09EC3EA2A) & 0xFF, ask_(0x7B9BA9DBEBFE7717) & 0xFF, ask_(0xB050D415E44AFE9D));
        }
    }

private:
    // La roue lance son propre flou a l'ouverture (9BE663D3), l'armurier le sien (6F9D18D6) avec le masque d'entites, redonne a chaque image.
    static constexpr uint32_t kWheelBlur = 0x9BE663D3, kShop = 0x6F9D18D6;
    void keep_clear(uint64_t) {
        if (g_setup.mask) call(0xCAC3F6CA6A721426, {object[0], object[1], 5, 0x3F800000}); // une seule fois, a la creation, ne prenait pas (essais du 26/12)
        if (!g_setup.light) return;
        // Deux lampes du cote de l'oeil, pour cette image seulement : une forte en haut a gauche, une douce en bas a droite. L'ancienne,
        // au-dessus et trois fois plus faible, laissait presque noire la face que l'on regarde (capture du 01/01/2027, 2 h 45).
        const View v = view(); const Vec at = here().at; const auto frame = recul::axes(v.look);
        const float far_ = (at.x - v.eye.x) * frame.ahead.x + (at.y - v.eye.y) * frame.ahead.y + (at.z - v.eye.z) * frame.ahead.z;
        const float side = (at.x - v.eye.x) * frame.right.x + (at.y - v.eye.y) * frame.right.y;
        const float power_now = lamp_power(hour_now(), g_setup.glow, g_setup.glow_day);
        const auto bits = [](float f) { uint32_t u; memcpy(&u, &f, 4); return (uint64_t)u; };
        const auto lamp = [&](Vec by_, float power) {
            const Vec l = recul::along(v.eye, frame, by_);
            call(0xF206D80B2D261FB3, {pair(l.x, l.y), pair(l.z, 0), 255, 250, 240, bits(3), bits(power * power_now)});
        };
        lamp({side - .30f, far_ * .35f, .35f}, 3); lamp({side + .45f, far_ * .30f, -.15f}, 1.25f); // 3 : la force preferee de DevilFlippy la nuit
    }
    void clear() {
        if (g_setup.bare) return;
        if (g_setup.backdrop == 1 && g_setup.mask) {
            const char* why = g_blur.spare(true, montage::g_base, g_setup.spare);
            montage::say("ARME3D flou de la roue : %s", why);
        } else {
            stop(kWheelBlur);
            if (g_setup.backdrop == 2) call(0x4750A74C6472A2B3, {kShop});
        }
        if (!g_setup.mask) return;
        call(0xCAC3F6CA6A721426, {object[0], object[1], 5, 0x3F800000});
        call(0x85AB03EB0552DC21, {});
    }
    static void stop(uint32_t effect) { call(0x0A91EC79125A3413, {effect}); call(0x03A0BBFA38903B3D, {effect}); }
    void blur(bool wheel_stays) { // defait clear()
        if (g_setup.bare) return;
        const bool wheels = g_setup.backdrop == 1 && g_setup.mask;
        g_blur.spare(false, montage::g_base, 0);
        if (g_setup.backdrop == 2) call(0x0A91EC79125A3413, {kShop});
        if (g_setup.mask) { call(0x800ACB87A9587917, {object[0], object[1]}); call(0x5C23C2F2A366875D, {}); }
        if (wheel_stays && !wheels) call(0x4750A74C6472A2B3, {kWheelBlur});
    }
    void measure() { // la boite de l'objet avec ses pieces, dans son propre repere (3C2FEC0 : deux adresses de 16 octets, moindre puis plus grand coin)
        alignas(16) float a[4] = {}, b[4] = {};
        call(0x5BEB396E809C3855, {object[0], object[1], (uint64_t)a, (uint64_t)b});
        real = {{a[0], a[1], a[2]}, {b[0], b[1], b[2]}};
        const Box w = box_of(model, real, silenced, sighted);
        montage::say("ARME3D mesure x %.3f a %.3f, y %.3f a %.3f, z %.3f a %.3f ; silencieux %d, lunette %d ; boite x %.2f a %.2f, z %.2f a %.2f", a[0], b[0], a[1], b[1], a[2], b[2], silenced, sighted, w.low.x, w.high.x, w.low.z, w.high.z);
    }
    void glide(bool at_once) {
        const Box w = box_of(model, real, silenced, sighted);
        const auto to = [&](float& v, float goal) { v = at_once || std::fabs(goal - v) < .001f ? goal : v + (goal - v) * .3f; };
        to(now_box.low.x, w.low.x); to(now_box.low.y, w.low.y); to(now_box.low.z, w.low.z); to(now_box.high.x, w.high.x); to(now_box.high.y, w.high.y); to(now_box.high.z, w.high.z);
    }
    void add(const std::vector<uint32_t>& items, uint64_t out[2]) { add_to(object[0], object[1], items, out); }
    void dress(uint64_t now) {
        const uint64_t a = object[0], b = object[1];
        call(0x5EF7C058F31248D7, {a, b, 0});       // ni chute
        call(0xF6BAC47309907DF6, {a, b, 0, 0, 0}); // ni choc
        call(0x37B27ED0E86B4B03, {a, b, 1}); show_in = 6; // visible, mais encore dans le corps du joueur, voir move()
        call(0x58378840A04BF80F, {a, b, 400});     // distance d'affichage, comme chez l'armurier
        check = now + 400;
        alignas(16) float low_[4] = {}, high_[4] = {};
        uint64_t kind_[2] = {};
        call(0x6DEF2C9A2589560C, {a, b}, kind_);
        if (kind_[0]) call(0x2FAB58182347222A, {kind_[0], (uint64_t)low_, (uint64_t)high_});
        const float x = high_[0] - low_[0];
        if (x > .05f && x < 2.5f) model = {{low_[0], low_[1], low_[2]}, {high_[0], high_[1], high_[2]}};
        measure(); glide(true); measure_at = now + 300;
        clear(); // hors du flou
        montage::say("ARME3D prete en %llu ms, %u pieces, modele %016llX, x %.2f a %.2f, y %.2f a %.2f, z %.2f a %.2f", (unsigned long long)(now - since), (unsigned)base.size(),
            (unsigned long long)kind_[0], low_[0], high_[0], low_[1], high_[1], low_[2], high_[2]);
        move(true);
    }
    Place here(bool tell = false) const {
        const auto [eye, look_, fov] = view();
        const Place p = fit(eye, look_, fov, now_box.low, now_box.high, zone_of(g_setup), g_setup.fill, g_setup.turn);
        if (tell) montage::say("ARME3D camera %.2f %.2f %.2f, angles %.3f %.3f %.3f, champ %.2f, arme posee %.2f %.2f %.2f", eye.x, eye.y, eye.z, look_.x, look_.y, look_.z, fov, p.at.x, p.at.y, p.at.z);
        return p;
    }
    // The blur spares an object only a few frames after it is first drawn (rc6 test: a hidden gun stayed blurred for three frames once shown).
    // So it is drawn first upright inside the player's body, out of sight, and jumps to its place once it is sharp.
    Place inside() const { return {vec(0x6C660BB25792A0F9, {owner.a, owner.b, 1}), {0, 1.5707963f, 0}}; }
    void move(bool tell = false) { // 8A3BB2FCB3507760, celle de l'armurier, ne fait qu'inscrire la demande dans une file (1458D0700) : jamais vue agir dans la roue
        const Place p = show_in ? inside() : here(tell);
        call(0x53E25C7ADC65CCAE, {object[0], object[1], pair(p.at.x, p.at.y), pair(p.at.z, 0), 0, 0, 0, 0});
        call(0x0121BBE16337CEB2, {object[0], object[1], pair(p.turn.x, p.turn.y), pair(p.turn.z, 0), 2, 1});
    }
    void remove() {
        veil(false); drop_cam(); look_at = 0;
        check = 0;
        const uint64_t left[2] = {object[0], object[1]};
        call(0x78DD3D9C6CE6EBD9, {(uint64_t)object});
        gone[0] = left[0]; gone[1] = left[1]; gone_at = GetTickCount64() + 500;
        montage::say("ARME3D supprimee, %d changements", changes);
        object[0] = object[1] = 0; state = none;
    }
};
} // namespace arme3d
