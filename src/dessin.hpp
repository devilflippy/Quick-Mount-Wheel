// QuickMountWheel : le dessin de la roue, dans le style de celle du jeu (captures de DevilFlippy du 26/12/2026, 2560x1440) : cartes sur un
// cercle fin, bandeau sombre, cadre blanc sur la choisie, titre turquoise au centre, touches en bas a droite.
// Tout est en hauteurs d'ecran autour du centre, ramene en fractions de la fenetre.
#pragma once
#include <cmath>
#include <initializer_list>
#include "roue.hpp"
#include "touches.hpp"

namespace dessin {
inline void (*g_poly)(const float*, int, uint32_t);
inline void (*g_text)(const char*, float, float, float, uint32_t, int, int);
inline float (*g_width)(const char*, float, int); // largeur d'un texte dans une police, en fraction de la fenetre
inline const roue::Table* g_words;
inline std::string say(const char* english) { return g_words ? g_words->say(english) : english; }
inline float g_ratio = 16.f / 9.f;
constexpr uint32_t kWhite = 0xFFFFFFFF, kTeal = 0x2BF5D0FF, kGray = 0xA8A8ACFF, kDark = 0x24263AE6, kLine = 0xE8ECF070, kInk = 0x15151CFF;
constexpr float kPi = 3.1415927f, kWide = .176f, kHigh = .113f, kFoot = .030f, kCenter = -.0125f;
inline int g_font = 2; // Bahnschrift Bold Condensed, la plus proche de celle du jeu
inline float sx(float x) { return .5f + x / g_ratio; }
inline float sy(float y) { return .5f + kCenter + y; }

inline void shape(std::initializer_list<float> xy, float ox, float oy, uint32_t c, float k = 1) {
    float v[64]; int n = 0;
    for (auto it = xy.begin(); it != xy.end() && n < 64; n += 2) { const float x = *it++, y = *it++; v[n] = sx(ox + k * x); v[n + 1] = sy(oy + k * y); }
    g_poly(v, n / 2, c);
}
inline void box(float x, float y, float w, float h, uint32_t c) { shape({x, y, x + w, y, x + w, y + h, x, y + h}, 0, 0, c); }
inline void frame(float x, float y, float w, float h, float t, uint32_t c) {
    box(x, y, w, t, c); box(x, y + h - t, w, t, c); box(x, y + t, t, h - 2 * t, c); box(x + w - t, y + t, t, h - 2 * t, c);
}
inline void round_box(float x, float y, float w, float h, float r, uint32_t c) {
    float v[48]; int n = 0;
    const float cx[4] = {x + w - r, x + w - r, x + r, x + r}, cy[4] = {y + r, y + h - r, y + h - r, y + r};
    for (int q = 0; q < 4; ++q) for (int i = 0; i < 6; ++i) { const float a = kPi / 2 * (q + i / 5.f); v[n++] = sx(cx[q] + r * sinf(a)); v[n++] = sy(cy[q] - r * cosf(a)); }
    g_poly(v, n / 2, c);
}
inline void disc(float x, float y, float r, uint32_t c) { float v[96]; for (int i = 0; i < 48; ++i) v[2 * i] = sx(x + r * cosf(2 * kPi * i / 48)), v[2 * i + 1] = sy(y + r * sinf(2 * kPi * i / 48)); g_poly(v, 48, c); }
// L'oeil d'Under Cover Carry : 1 vert, 2 rouge, 3 barre d'une croix. k : demi-largeur.
inline void eye(float x, float y, float k, int state) {
    constexpr uint32_t dark = 0x080808FF, red = 0xE0303CFF, green = 0x35C46AFF;
    for (int j = 0; j < 2; ++j) {
        float v[52];
        for (int i = 0; i < 26; ++i) {
            const float t = (i <= 12 ? i : 25 - i) / 6.f - 1;
            v[2 * i] = sx(x + t * k * (j ? .86f : 1)); v[2 * i + 1] = sy(y + (i <= 12 ? -1 : 1) * k * (j ? .53f : .64f) * (1 - t * t));
        }
        g_poly(v, 26, j ? state == 1 ? green : state == 2 ? red : kWhite : dark);
    }
    disc(x, y, k * .41f, dark);
    if (state != 3) { disc(x - k * .12f, y - k * .12f, k * .11f, kWhite); return; }
    for (int j = 0; j < 2; ++j) {
        const float d = .7071f * k * (j ? .10f : .21f), e = .61f * k;
        const uint32_t c = j ? red : dark;
        shape({-e - d, e - d, e - d, -e - d, e + d, -e + d, -e + d, e + d}, x, y, c);
        shape({-e + d, -e - d, e + d, e - d, e - d, e + d, -e - d, -e + d}, x, y, c); // un quart de tour, meme sens de trace
    }
}
inline void text(const char* s, float x, float y, float size, uint32_t c, int align = 1, bool edge = true) {
    if (edge) for (int i = 0; i < 8; ++i) g_text(s, sx(x + .0016f * sinf(i * kPi / 4)), sy(y + .0016f * cosf(i * kPi / 4)), size, (kInk & ~0xFFu) | (c & 0xFF), align, g_font);
    g_text(s, sx(x), sy(y), size, c, align, g_font);
}
inline float width(const char* s, float size) { return g_width(s, size, g_font) * g_ratio; }
inline std::string capitals(std::string s) { // é, à, ç... comprises
    for (size_t i = 0; i < s.size(); ++i) {
        auto& c = (unsigned char&)s[i];
        if (c >= 'a' && c <= 'z') c -= 32;
        else if (c == 0xC3 && i + 1 < s.size()) { auto& d = (unsigned char&)s[++i]; if (d >= 0xA0 && d <= 0xBE && d != 0xB7) d -= 32; }
        else if ((c == 0xC4 || c == 0xC5) && i + 1 < s.size()) { // polonais et voisins : la minuscule suit la majuscule
            auto& d = (unsigned char&)s[++i];
            const int u = (c & 31) << 6 | (d & 63);
            const bool odd = (u >= 0x139 && u <= 0x148) || u >= 0x179; // ici la minuscule est paire
            if (u != 0x131 && u != 0x138 && u != 0x149 && u != 0x17F && (u & 1) == (odd ? 0 : 1)) { const int m = u - 1; c = (unsigned char)(0xC0 | m >> 6); d = (unsigned char)(0x80 | (m & 63)); }
        } else if ((c == 0xD0 || c == 0xD1) && i + 1 < s.size()) { // russe
            auto& d = (unsigned char&)s[++i];
            int u = (c & 31) << 6 | (d & 63);
            if (u >= 0x430 && u <= 0x44F) u -= 32; else if (u >= 0x450 && u <= 0x45F) u -= 80;
            c = (unsigned char)(0xC0 | u >> 6); d = (unsigned char)(0x80 | (u & 63));
        }
        else if (c >= 0xC0) while (i + 1 < s.size() && ((unsigned char)s[i + 1] & 0xC0) == 0x80) ++i;
    }
    return s;
}
// un texte ramene a la largeur donnee
inline void fit(const std::string& s, float x, float y, float size, float most, uint32_t c, bool edge = true) {
    const float w = width(s.c_str(), size), k = w > most ? most / w : 1;
    text(s.c_str(), x, y + size * (1 - k) / 2, size * k, c, 1, edge);
}

inline void glyph(int kind, float x, float y, uint32_t c, float k) {
    const auto b = [&](float x0, float y0, float w, float h) { shape({x0, y0, x0 + w, y0, x0 + w, y0 + h, x0, y0 + h}, x, y, c, k); };
    switch (kind) {
    case 0: // lunette
        b(-.020f, -.0055f, .040f, .011f); shape({-.032f, -.010f, -.020f, -.0055f, -.020f, .0055f, -.032f, .010f}, x, y, c, k);
        shape({.020f, -.0055f, .030f, -.0085f, .030f, .0085f, .020f, .0055f}, x, y, c, k); b(-.005f, -.0105f, .010f, .005f);
        b(-.013f, .0055f, .005f, .006f); b(.008f, .0055f, .005f, .006f); b(-.018f, .0115f, .036f, .004f); break;
    case 1: // mires : hausse et guidon
        b(-.026f, .008f, .052f, .0055f); shape({-.020f, .008f, -.018f, -.010f, -.013f, -.010f, -.013f, -.002f, -.009f, -.002f, -.009f, -.010f, -.004f, -.010f, -.002f, .008f}, x, y, c, k);
        shape({.011f, .008f, .014f, -.011f, .017f, -.011f, .020f, .008f}, x, y, c, k); break;
    case 2: // silencieux
        b(-.018f, -.0085f, .050f, .017f); b(-.0235f, -.0045f, .004f, .009f); b(-.035f, -.0035f, .010f, .007f); break;
    case 3: // poignee avant
        b(-.018f, -.017f, .036f, .006f); shape({-.0085f, -.011f, .0085f, -.011f, .0065f, .012f, .0085f, .018f, -.0085f, .018f, -.0065f, .012f}, x, y, c, k); break;
    case 4: // lampe
        b(-.030f, -.0055f, .034f, .011f); shape({.004f, -.0055f, .014f, -.011f, .020f, -.011f, .020f, .011f, .014f, .011f, .004f, .0055f}, x, y, c, k);
        b(-.018f, -.0085f, .007f, .003f); break;
    default: // chargeur
        shape({-.011f, -.019f, .009f, -.019f, .0085f, -.004f, .0145f, .017f, -.0045f, .021f, -.0105f, .000f}, x, y, c, k); break;
    }
}
inline void icon(int kind, float x, float y, uint32_t c) { // cerne noir, comme les armes de la roue du jeu
    for (int i = 0; i < 8; ++i) glyph(kind, x + .0018f * sinf(i * kPi / 4), y + .0018f * cosf(i * kPi / 4), (kInk & ~0xFFu) | (c & 0xFF), 1.15f);
    glyph(kind, x, y, c, 1.15f);
}
// Les deux signes dessines par DevilFlippy (26/12) : la piece retiree sous une croix rouge, la case verrouillee sous un sens interdit
constexpr uint32_t kRed = 0xB3121FFF;
constexpr float kCardW = .1752f, kCardH = .1120f;
// Les symboles de la ligne MODIF du jeu, retraces en formes simples (choix de DevilFlippy, 26/12) : sombre sur rond clair, ou eteint quand la case est
// indisponible. x, y : centre, r : rayon du rond ; les formes sont en fractions du rayon.
inline void badge_glyph(int kind, float x, float y, float r, bool on, bool disc_back, uint32_t ink) {
    const uint32_t back = on ? 0xBBBBBEFF : 0x22212DFF;
    const auto s = [&](std::initializer_list<float> p, uint32_t c) { shape(p, x, y, c, r); };
    const auto round = [&](float x0, float y0, float w, float h, float q, uint32_t c) { round_box(x + r * x0, y + r * y0, r * w, r * h, r * q, c); };
    const auto dot = [&](float cx, float cy, float q, uint32_t c) { disc(x + r * cx, y + r * cy, r * q, c); };
    if (disc_back) {
        disc(x, y, r, on ? back : 0x34333FFF);
        if (!on) disc(x, y, r * .965f, back);
    }
    switch (kind) {
    case 0: case 1: { // viseur : fenetre arrondie, point, socle
        if (!disc_back) {
            // Une fenetre ouverte laisse voir la carte a travers le pictogramme.
            round(-.46f, -.55f, .92f, .12f, .05f, ink);
            round(-.46f, -.49f, .12f, .79f, .05f, ink);
            round(.34f, -.49f, .12f, .79f, .05f, ink);
            round(-.51f, .23f, 1.02f, .24f, .05f, ink);
            dot(0, -.10f, .085f, ink);
            break;
        }
        const auto arch = [&](float a, float top, float foot, uint32_t c) {
            float v[40]; int n = 0;
            for (int i = 0; i <= 12; ++i) { const float g = kPi * i / 12; v[n++] = sx(x - r * a * cosf(g)); v[n++] = sy(y + r * (top + a * .80f - a * .80f * sinf(g))); }
            v[n++] = sx(x + r * a); v[n++] = sy(y + r * foot); v[n++] = sx(x - r * a); v[n++] = sy(y + r * foot);
            g_poly(v, n / 2, c);
        };
        arch(.48f, -.61f, .40f, ink); round(-.48f, .20f, .96f, .33f, .05f, ink); arch(.37f, -.50f, .22f, back); dot(0, -.11f, .085f, ink); break;
    }
    case 2: round(-.71f, -.16f, .13f, .32f, .03f, ink); round(-.49f, -.18f, 1.21f, .36f, .07f, ink); break;
    case 3:
        round(-.35f, -.67f, .70f, .17f, .04f, ink); s({-.26f, -.51f, .26f, -.51f, .13f, -.33f, -.13f, -.33f}, ink); round(-.21f, -.34f, .39f, 1.00f, .07f, ink);
        for (int i = 0; i < 4; ++i) dot(.165f, -.20f + .22f * i, .055f, ink);
        if (disc_back) { dot(-.10f, -.55f, .045f, back); dot(.10f, -.55f, .045f, back); }
        break;
    case 4:
        round(-.63f, -.24f, .90f, .47f, .03f, ink); s({.16f, -.24f, .26f, -.33f, .58f, -.40f, .63f, -.36f, .63f, .36f, .58f, .40f, .26f, .33f, .16f, .23f}, ink);
        if (disc_back) round(-.28f, -.07f, .26f, .14f, .03f, back);
        break;
    default: s({-.43f, -.58f, -.11f, -.61f, -.10f, -.53f, -.01f, -.52f, 0, -.28f, .11f, -.02f, .26f, .18f, .49f, .33f, .22f, .66f, -.07f, .40f, -.28f, .11f, -.40f, -.25f}, ink); break;
    }
}
inline void badge(int kind, float x, float y, float r, bool on, bool disc_back = true) {
    if (disc_back) {
        badge_glyph(kind, x, y, r, on, true, on ? 0x1E1D29FF : 0x66666FFF);
        return;
    }
    const float stroke = r * .05f;
    constexpr uint32_t edge = 0x202530FF;
    badge_glyph(kind, x - stroke, y, r, on, false, edge);
    badge_glyph(kind, x + stroke, y, r, on, false, edge);
    badge_glyph(kind, x, y - stroke, r, on, false, edge);
    badge_glyph(kind, x, y + stroke, r, on, false, edge);
    badge_glyph(kind, x, y, r, on, false, on ? 0xF1F4F5FF : 0xA7AEB8FF);
}
inline void card(float x, float y, bool fitted) { // la carte du jeu, imitee : fond clair, bord fin, lueur turquoise en bas
    constexpr float a = kCardW / 2, b = kCardH / 2;
    box(x - a, y - b, kCardW, kCardH, 0xFFFFFF1E); frame(x - a, y - b, kCardW, kCardH, .0010f, 0x46464CB0);
    for (int i = 0; fitted && i < 6; ++i) {
        const float w = a * (1 - i * .05f), h = .015f * (1 - i / 6.f);
        float v[28]; int n = 0;
        for (int k = 0; k <= 12; ++k) { const float g = kPi * k / 12; v[n++] = sx(x - w * cosf(g)); v[n++] = sy(y + b - h * sinf(g)); }
        g_poly(v, n / 2, (kTeal & ~0xFFu) | 0x30);
    }
}
inline void absent(float x, float y) { // la pastille grisee de la ligne « Modif. »
    disc(x + .030f, y - .016f, .0125f, 0x2A2C3AF0);
    shape({-.0085f, .0065f, .0065f, -.0085f, .0085f, -.0065f, -.0065f, .0085f}, x + .030f, y - .016f, 0x9A9CA8FF);
}

// une touche blanche, ou une souris au bouton rouge ; rend sa largeur
inline bool g_playstation = false;
inline float pad_key(int vk, float right, float y, bool from_left) { // un bouton de manette, blanc comme les touches du jeu
    using namespace manette;
    const bool ps = g_playstation;
    if (vk >= A && vk <= Y) {
        const float r = .0140f, x = from_left ? right + r : right - r;
        disc(x, y, r, kWhite);
        const auto bar = [&](float x0, float y0, float x1, float y1) { // un trait epais
            const float dx = x1 - x0, dy = y1 - y0, l = std::sqrt(dx * dx + dy * dy), nx = -dy / l * .0011f, ny = dx / l * .0011f;
            shape({x0 + nx, y0 + ny, x1 + nx, y1 + ny, x1 - nx, y1 - ny, x0 - nx, y0 - ny}, x, y, kInk);
        };
        if (!ps) { const char t[2] = {"ABXY"[vk - A], 0}; text(t, x, y - .020f * .62f, .020f, kInk, 1, false); }
        else if (vk == A) bar(-.0062f, -.0062f, .0062f, .0062f), bar(-.0062f, .0062f, .0062f, -.0062f);
        else if (vk == B) disc(x, y, .0078f, kInk), disc(x, y, .0056f, kWhite);
        else if (vk == X) bar(-.0067f, -.0056f, .0067f, -.0056f), bar(-.0067f, .0056f, .0067f, .0056f), bar(-.0056f, -.0056f, -.0056f, .0056f), bar(.0056f, -.0056f, .0056f, .0056f);
        else bar(0, -.0080f, .0076f, .0050f), bar(0, -.0080f, -.0076f, .0050f), bar(-.0080f, .0050f, .0080f, .0050f);
        return 2 * r;
    }
    if (vk >= Up && vk <= Right) { // la croix, la branche voulue en rouge
        const float r = .0135f, a = .0046f, x = from_left ? right + r : right - r;
        box(x - a, y - r, 2 * a, 2 * r, kWhite); box(x - r, y - a, 2 * r, 2 * a, kWhite);
        const float l = r - a - .0008f, k = a - .0010f;
        const uint32_t red = 0xE0303CFF;
        if (vk == Up) box(x - k, y - r + .0010f, 2 * k, l, red); else if (vk == Down) box(x - k, y + a, 2 * k, l - .0002f, red);
        else if (vk == Left) box(x - r + .0010f, y - k, l, 2 * k, red); else box(x + a, y - k, l - .0002f, 2 * k, red);
        return 2 * r;
    }
    const char* s = vk == LB ? ps ? "L1" : "LB" : vk == RB ? ps ? "R1" : "RB" : vk == LT ? ps ? "L2" : "LT" : vk == RT ? ps ? "R2" : "RT" :
                    vk == LS ? ps ? "L3" : "LS" : vk == RS ? ps ? "R3" : "RS" : vk == Menu ? "≡" : "▭";
    const bool stick = vk == LS || vk == RS;
    const float w = stick ? .028f : .032f, x = from_left ? right : right - w;
    if (stick) disc(x + w / 2, y, w / 2, kWhite); else round_box(x, y - .012f, w, .024f, .0070f, kWhite);
    text(s, x + w / 2, y - .017f * .62f, .017f, kInk, 1, false);
    return w;
}
inline float key(int vk, float right, float y, bool from_left = false) {
    if (manette::is(vk)) return pad_key(vk, right, y, from_left);
    const bool mouse = vk == VK_LBUTTON || vk == VK_RBUTTON || vk == VK_MBUTTON || vk >= touches::kWheelUp;
    std::string s = vk == VK_UP ? "↑" : vk == VK_DOWN ? "↓" : vk == VK_LEFT ? "←" : vk == VK_RIGHT ? "→" : capitals(say(touches::shown(vk).c_str()));
    const float size = s.size() > 3 || (s.size() > 1 && (s[0] & 0x80) == 0) ? .013f : .020f;
    const float w = mouse ? .020f : std::max(.026f, width(s.c_str(), size) + .010f), x = from_left ? right : right - w;
    if (mouse) {
        round_box(x, y - .014f, w, .028f, .0098f, kWhite);
        const uint32_t red = 0xE0303CFF;
        if (vk == VK_LBUTTON) shape({.0015f, -.002f, .0015f, -.006f, .0040f, -.0105f, .0090f, -.0125f, .0090f, -.002f}, x, y, red);
        else if (vk == VK_RBUTTON) shape({.0185f, -.002f, .0185f, -.006f, .0160f, -.0105f, .0110f, -.0125f, .0110f, -.002f}, x, y, red);
        else round_box(x + .0075f, y - .010f, .005f, .010f, .0025f, red);
        box(x + .001f, y - .0015f, w - .002f, .0012f, kInk);
    } else {
        round_box(x, y - .014f, w, .028f, .0035f, kWhite);
        text(s.c_str(), x + w / 2, y - size * .62f, size, kInk, 1, false);
    }
    return w;
}

struct State { int lamp = -1; bool suppressed = false, has_suppressor = false; }; // lamp : -1 absente, 0 eteinte, 1 allumee

inline void draw(const roue::Wheel& w, const roue::Table& table, const touches::Keys& keys, const State& state) {
    const int n = (int)w.spots.size();
    // l'onglet blanc du haut, entre les touches qui font tourner
    const std::string gun = capitals(table.name(w.weapon));
    const float tab = std::max(.105f, width(gun.c_str(), .024f) + .030f), top = -.412f;
    box(-tab / 2, top, tab, .032f, kWhite);
    text(gun.c_str(), 0, top + .0015f, .024f, 0x1E2032FF, 1, false);

    float cx[16], cy[16];
    const int shown = std::min(n, 16);
    for (int i = 0; i < shown; ++i) { cx[i] = .2695f * sinf(2 * kPi * i / n); cy[i] = -.2535f * cosf(2 * kPi * i / n); }
    for (int i = 0; i < 120; ++i) { // le cercle, entre les cartes seulement
        const float a = 2 * kPi * i / 120, b = a + 2 * kPi / 120, x = .2535f * sinf((a + b) / 2), y = -.2535f * cosf((a + b) / 2);
        bool under = false;
        for (int k = 0; k < shown; ++k) under |= std::fabs(x - cx[k]) < kWide / 2 + .003f && std::fabs(y - cy[k]) < kHigh / 2 + .003f;
        if (!under) shape({.2530f * sinf(a), -.2530f * cosf(a), .2540f * sinf(a), -.2540f * cosf(a), .2540f * sinf(b), -.2540f * cosf(b), .2530f * sinf(b), -.2530f * cosf(b)}, 0, 0, 0x2A2C3890);
    }
    for (int i = 0; i < shown; ++i) {
        const roue::Spot& s = w.spots[i];
        const bool on = i == w.hover;
        const float x = cx[i] - kWide / 2, y = cy[i] - kHigh / 2, foot = y + kHigh - kFoot;
        box(x, y, kWide, kHigh - kFoot, on ? 0xE8E4E258 : 0x9A98A03C);
        if (s.on) for (int k = 0; k < 5; ++k) { // la lueur turquoise du bas
            const float r = 1 - .13f * k, h = .017f * r;
            float v[28];
            for (int j = 0; j < 14; ++j) { const float a = kPi * j / 13; v[2 * j] = sx(cx[i] - kWide / 2 * r * cosf(a)); v[2 * j + 1] = sy(foot - h * sinf(a)); }
            g_poly(v, 14, 0x2BE8C82C);
        }
        box(x, foot, kWide, kFoot, kDark);
        frame(x, y, kWide, kHigh, .0008f, kLine);
        if (on) frame(x - .0035f, y - .0035f, kWide + .007f, kHigh + .007f, .0035f, kWhite);
        icon(s.kind, cx[i], y + (kHigh - kFoot) / 2 - .002f, s.nothing() ? 0x8A8C9670 : s.on ? kWhite : 0xD8D8DC90);
        if (s.nothing()) absent(cx[i] + .038f, y + .030f);
        fit(capitals(s.on ? table.name(s.on) : s.nothing() ? say("None owned") : say("Empty")), cx[i], foot + .0035f, .0205f, kWide - .014f, s.on ? kWhite : 0x9A9CA8FF);
    }

    const float most = .30f;
    if (w.busy()) fit(capitals(say("Fitting...")), 0, -.030f, .030f, most, kTeal);
    else if (w.hover >= 0 && w.hover < n) {
        const roue::Spot& s = w.spots[w.hover];
        const uint32_t item = s.choices.empty() ? s.on : s.choices[s.pick];
        const std::string what = s.nothing() ? say("None owned") : item ? table.name(item) : s.on ? table.name(s.on) : say("Empty");
        fit(capitals(what), 0, -.040f, .030f, most, kTeal);
        fit(capitals(!w.message.empty() ? w.message : say(roue::kKindName[s.kind])), 0, -.004f, .025f, most, !w.message.empty() ? 0xFF8A70FF : kGray);
        const int dots = (int)s.choices.size();
        if (dots > 1) { // les points entre les deux touches qui font defiler les pieces
            const float side = (dots - 1) / 2.f * .018f + .022f;
            if (!keys.of[touches::piece_avant].empty()) key(keys.of[touches::piece_avant][0], -side, .044f);
            if (!keys.of[touches::piece_apres].empty()) key(keys.of[touches::piece_apres][0], side, .044f, true);
        }
        for (int i = 0; dots > 1 && i < dots && i < 16; ++i) {
            const float x = (i - (dots - 1) / 2.f) * .018f;
            disc(x, .044f, .0062f, kInk); disc(x, .044f, .0050f, i == (int)s.pick ? kWhite : 0x90929CFF);
        }
    }

    // les commandes, en bas a droite
    float right = g_ratio / 2 - .0225f;
    const float y = .4735f;
    const auto prompt = [&](int action, const std::string label) {
        if (keys.of[action].empty()) return;
        right -= key(keys.of[action][0], right, y) + .010f;
        const std::string s = capitals(say(label.c_str()));
        text(s.c_str(), right, y - .0165f, .026f, kWhite, 2);
        right -= width(s.c_str(), .026f) + .022f;
    };
    prompt(touches::fermer, "Back");
    if (!w.busy()) {
        if (state.suppressed) prompt(touches::silencieux, "Stow suppressor");
        else if (state.has_suppressor) prompt(touches::silencieux, "Equip suppressor");
        if (state.lamp >= 0) prompt(touches::lampe, state.lamp ? "Flashlight on" : "Flashlight off");
        if (w.hover >= 0 && w.hover < n && w.spots[w.hover].offer()) prompt(touches::valider, w.spots[w.hover].choices[w.spots[w.hover].pick] ? "Fit" : "Remove");
    }
}
} // namespace dessin
