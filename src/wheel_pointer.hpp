// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cmath>
#include <cstdint>

namespace qmw {
// Mouse deltas are in Windows screen pixels. Stick input is already normalized.
// A pause ends a gesture, but the selected slot stays until the next gesture.
struct WheelPointer {
    static constexpr int defaultRadius = 40;
    static constexpr float deadZone = .35f;  // within a gesture already under way
    static constexpr float freshZone = .60f; // to start a new one: hand recoil and scrolling drift stay below it
    float x = 0, y = 0;
    uint64_t lastMotion = 0;
    bool stick = false;
    bool fresh = true; // no slot chosen yet by the current mouse gesture

    void step(float dx, float dy, float sx, float sy, bool keyboardHeld, bool mouseEnabled,
              int radius, int height, uint64_t now) {
        if (!keyboardHeld && (sx != 0 || sy != 0)) {
            x = sx; y = sy; stick = true; fresh = false;
            return;
        }
        // Never carry the previous stick direction over into the mouse accumulator.
        if (stick || !mouseEnabled) *this = {};
        if (!mouseEnabled || (dx == 0 && dy == 0)) return;
        if (radius && now - lastMotion >= 140) rest();
        lastMotion = now;
        const float scale = radius ? float(radius) : .1f * float(height > 0 ? height : 1);
        x += dx / scale;
        y += dy / scale;
        const float length = std::sqrt(x*x + y*y);
        if (length > 1) { x /= length; y /= length; }
        if (!radius || length >= freshZone) fresh = false;
    }

    // The slot stays selected, the next movement starts a new gesture.
    void rest() { x = y = 0; fresh = true; }

    bool active() const { return !fresh && x*x + y*y >= deadZone*deadZone; }
};
} // namespace qmw
