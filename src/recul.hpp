// Degager l'arme 3D : elle est posee a un metre environ de l'oeil, donc un mur plus proche la coupe ou la cache (captures de DevilFlippy, 01/01/2027).
// Le decor est flou pendant la page : on recule la camera juste assez pour que la zone de l'arme soit libre. Calcul seul ici, sans appel au jeu.
#pragma once
#include <algorithm>
#include <cmath>

namespace recul {
template <class V> struct Axes { V right, ahead, up; };
template <class V> Axes<V> axes(V look) {
    const float sx = std::sin(look.x), cx = std::cos(look.x), sz = std::sin(look.z), cz = std::cos(look.z);
    return {{cz, sz, 0}, {-sz * cx, cz * cx, sx}, {sz * sx, -cz * sx, cx}};
}
template <class V> V along(V from, const Axes<V>& a, V by) { // by : droite, avant, haut
    return {from.x + a.right.x * by.x + a.ahead.x * by.y + a.up.x * by.z, from.y + a.right.y * by.x + a.ahead.y * by.y + a.up.y * by.z, from.z + a.right.z * by.x + a.ahead.z * by.y + a.up.z * by.z};
}
struct Window { float left, right, low, high; }; // la zone de l'arme, a un metre de l'oeil
// La profondeur libre devant l'oeil, sur neuf rayons. ray(a, b) rend la longueur libre de a vers b.
template <class V, class Ray> float open_depth(V eye, const Axes<V>& a, const Window& w, float need, Ray&& ray) {
    float best = need;
    for (int i = 0; i < 9 && best > .05f; ++i) {
        const float x = w.left + (w.right - w.left) * (i % 3) / 2, y = w.low + (w.high - w.low) * (i / 3) / 2;
        best = std::min(best, ray(eye, along(eye, a, V{x * need, need, y * need})) / std::sqrt(1 + x * x + y * y));
    }
    return best;
}
// Le deplacement (droite, avant, haut) qui degage la zone ; faux si rien n'est mieux que de rester la. depth : la profondeur obtenue.
template <class V, class Ray> bool search(V eye, const Axes<V>& a, const Window& w, float need, Ray&& ray, V& by, float& depth) {
    constexpr float kSkin = .12f; // la camera reste a cette distance de ce qu'elle a derriere elle
    const float here = depth = open_depth(eye, a, w, need, ray);
    by = {};
    if (here >= need - .01f) return false;
    const float step = need - here + .03f;
    constexpr float kWays[][3] = {{0, -1, 0}, {0, -.9f, .43f}, {-.5f, -.86f, 0}, {.5f, -.86f, 0}, {0, 0, 1}, {-1, 0, 0}, {1, 0, 0}};
    for (const auto& way : kWays) for (const float k : {1.f, 1.35f}) {
        const float wish = std::min(step * k, 2.f), reach = wish + kSkin;
        const float far_ = std::min(wish, ray(eye, along(eye, a, V{way[0] * reach, way[1] * reach, way[2] * reach})) - kSkin); // jusqu'au mur de derriere
        if (far_ < .05f) break;
        const V move{way[0] * far_, way[1] * far_, way[2] * far_};
        const float got = open_depth(along(eye, a, move), a, w, need, ray);
        if (got > depth + .05f) depth = got, by = move;
        if (got >= need - .01f) return true;
        if (far_ < wish) break;
    }
    return depth > here + .15f; // a l'etroit : mieux que rien
}
} // namespace recul
