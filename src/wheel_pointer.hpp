// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cmath>
#include <cstdint>

namespace qmw {
// The game's own weapon wheel, measured without the mod (291 samples, 3 mismatches): mouse movement adds up from the centre, stops at a
// circle 250 px wide in radius, and picks a slot past 70 % of it. Nothing resets it while the wheel stays open.
// Mouse deltas are in Windows screen pixels. Stick input is already normalized.
struct WheelPointer {
    static constexpr float gameRadius = 250;
    static constexpr float deadZone = .70f, stickZone = .35f;
    static constexpr int defaultSensitivity = 100; // percent of the game's wheel
    float x = 0, y = 0;
    bool stick = false;

    void step(float dx, float dy, float sx, float sy, bool keyboardHeld, bool mouseEnabled, int sensitivity) {
        if (!keyboardHeld && (sx != 0 || sy != 0)) {
            x = sx; y = sy; stick = true;
            return;
        }
        // Never carry the previous stick direction over into the mouse accumulator.
        if (stick || !mouseEnabled) *this = {};
        if (!mouseEnabled) return;
        const float scale = float(sensitivity) / (100 * gameRadius);
        x += dx * scale;
        y += dy * scale;
        const float length = std::sqrt(x*x + y*y);
        if (length > 1) { x /= length; y /= length; }
    }

    bool active() const { const float zone = stick ? stickZone : deadZone; return x*x + y*y >= zone*zone; }
};
} // namespace qmw
