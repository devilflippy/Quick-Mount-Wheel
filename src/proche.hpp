// L'arme 3D devant les obstacles : posee a un metre de l'oeil, un mur plus proche la coupait (captures de DevilFlippy, 01/01/2027). Elle est donc
// posee plus pres et reduite d'autant : meme image, mais devant le mur. Reculer la camera a ete essaye : le jeu ferme alors sa roue.
// Calcul seul ici, sans appel au jeu.
#pragma once
#include <algorithm>
#include <cmath>

namespace proche {
template <class V> struct Axes { V right, ahead, up; };
template <class V> Axes<V> axes(V look) {
    const float sx = std::sin(look.x), cx = std::cos(look.x), sz = std::sin(look.z), cz = std::cos(look.z);
    return {{cz, sz, 0}, {-sz * cx, cz * cx, sx}, {sz * sx, -cz * sx, cx}};
}
template <class V> V along(V from, const Axes<V>& a, V by) { // by : droite, avant, haut
    return {from.x + a.right.x * by.x + a.ahead.x * by.y + a.up.x * by.z, from.y + a.right.y * by.x + a.ahead.y * by.y + a.up.y * by.z, from.z + a.right.z * by.x + a.ahead.z * by.y + a.up.z * by.z};
}
struct Window { float left, right, low, high; }; // la zone de l'arme, a un metre de l'oeil
// La profondeur libre devant l'oeil, sur neuf rayons, jusqu'a need. ray(a, b) rend la longueur libre de a vers b.
template <class V, class Ray> float open_depth(V eye, const Axes<V>& a, const Window& w, float need, Ray&& ray) {
    float best = need;
    for (int i = 0; i < 9 && best > .05f; ++i) {
        const float x = w.left + (w.right - w.left) * (i % 3) / 2, y = w.low + (w.high - w.low) * (i / 3) / 2;
        best = std::min(best, ray(eye, along(eye, a, V{x * need, need, y * need})) / std::sqrt(1 + x * x + y * y));
    }
    return best;
}
// La reduction : usual quand rien ne gene, moins si un obstacle est plus proche, jamais au point de passer dans la coupe proche de la camera.
// nearest et farthest : profondeurs de l'arme a sa vraie taille. was : la reduction actuelle, gardee tant qu'elle convient (pas de va-et-vient).
inline float shrink(float free_, float nearest, float farthest, float clip, float usual, float was) {
    const float least = std::clamp((clip + .02f) / std::max(nearest, .05f), .05f, usual);
    const float want = std::clamp(free_ * .85f / farthest, least, usual);
    return was >= least && was <= usual && was * farthest < free_ * .95f && want < was * 1.25f ? was : want;
}
} // namespace proche
