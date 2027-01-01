#include "recul.hpp"
#include <cstdio>
#include <functional>
struct V { float x = 0, y = 0, z = 0; };
int failed = 0;
#define OK(x) do { if (!(x)) { ++failed; printf("FAIL line %d\n", __LINE__); } } while (0)
// Walls are half-spaces n.p <= d ; the eye looks along +y.
struct Wall { V n; float d; };
int main() {
    const auto a = recul::axes(V{0, 0, 0});
    const recul::Window w{-.83f, .11f, -.47f, .09f};
    const auto run = [&](std::initializer_list<Wall> walls, V& by, float& depth) {
        const auto ray = [&](V from, V to) {
            const V d{to.x - from.x, to.y - from.y, to.z - from.z}; const float all = std::hypot(d.x, d.y, d.z); float t = 1;
            for (const Wall& k : walls) {
                const float at = k.n.x * from.x + k.n.y * from.y + k.n.z * from.z, go = k.n.x * d.x + k.n.y * d.y + k.n.z * d.z;
                if (go > 1e-6f) t = std::min(t, std::max(0.f, (k.d - at) / go));
            }
            return all * t;
        };
        return recul::search(V{}, a, w, 1.2f, ray, by, depth);
    };
    V by; float depth;
    OK(!run({}, by, depth) && depth > 1.19f);                                   // open ground: the camera stays
    OK(run({{{0, 1, 0}, .4f}}, by, depth) && by.y < -.79f && by.y > -.9f && by.x == 0 && depth > 1.18f); // wall ahead: straight back, just enough
    OK(run({{{0, 1, 0}, .4f}, {{0, -1, 0}, .6f}}, by, depth) && by.y > -.49f && depth > .7f && depth < 1.1f); // corridor: part of the way
    OK(run({{{-1, 0, 0}, .2f}}, by, depth) && by.x > .3f && depth > 1.18f);       // wall on the left: aside
    OK(!run({{{0, 1, 0}, .4f}, {{0, -1, 0}, .1f}, {{1, 0, 0}, .1f}, {{-1, 0, 0}, .1f}, {{0, 0, 1}, .1f}}, by, depth)); // boxed in
    const auto t = recul::axes(V{.3f, 0, 1.1f});
    OK(std::fabs(t.right.x * t.ahead.x + t.right.y * t.ahead.y + t.right.z * t.ahead.z) < 1e-5f && std::fabs(t.up.x * t.ahead.x + t.up.y * t.ahead.y + t.up.z * t.ahead.z) < 1e-5f);
    printf(failed ? "recul: %d failed\n" : "recul: all passed\n", failed);
    return failed != 0;
}
