#include "proche.hpp"
#include <cstdio>
struct V { float x = 0, y = 0, z = 0; };
int failed = 0;
#define OK(x) do { if (!(x)) { ++failed; printf("FAIL line %d\n", __LINE__); } } while (0)
int main() {
    const auto a = proche::axes(V{.3f, 0, 1.1f});
    OK(std::fabs(a.right.x * a.ahead.x + a.right.y * a.ahead.y + a.right.z * a.ahead.z) < 1e-5f && std::fabs(a.up.x * a.ahead.x + a.up.y * a.ahead.y + a.up.z * a.ahead.z) < 1e-5f);
    const auto flat = proche::axes(V{});
    const proche::Window w{-.83f, .11f, -.47f, .09f};
    const auto wall = [](float at) { return [at](V from, V to) { // a wall across the view, at this distance
        const V d{to.x - from.x, to.y - from.y, to.z - from.z}; const float all = std::hypot(d.x, d.y, d.z);
        return d.y <= 0 ? all : all * std::min(1.f, (at - from.y) / d.y); }; };
    OK(std::fabs(proche::open_depth(V{}, flat, w, 1.2f, wall(9)) - 1.2f) < .001f);
    OK(std::fabs(proche::open_depth(V{}, flat, w, 1.2f, wall(.4f)) - .4f) < .001f);
    OK(proche::shrink(1.2f, .7f, 1.2f, .05f, .5f, 0) == .5f);                 // open ground: the usual size
    const float k = proche::shrink(.4f, .7f, 1.2f, .05f, .5f, .5f);
    OK(k * 1.2f < .4f && k * .7f > .05f && k < .5f);                          // wall: wholly in front of it and past the near plane
    OK(proche::shrink(.41f, .7f, 1.2f, .05f, .5f, k) == k);                   // no flutter
    OK(proche::shrink(1.2f, .7f, 1.2f, .05f, .5f, k) == .5f);                 // the wall is gone
    OK(proche::shrink(.02f, .7f, 1.2f, .1f, .5f, .5f) * .7f >= .119f);        // nose against the wall: never behind the near plane
    printf(failed ? "proche: %d failed\n" : "proche: all passed\n", failed);
    return failed != 0;
}
