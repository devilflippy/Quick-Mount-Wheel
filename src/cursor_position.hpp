// SPDX-FileCopyrightText: 2026 DevilFlippy
// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <windows.h>

namespace qmw {
// A low level mouse hook reports physical pixels. GetCursorPos answers in the calling thread's own scale, and the game's
// program is not DPI aware: at 125 % it says 432 where the hook says 540. Subtracting one from the other then added a large
// jump, down and to the right, to every movement. Both must be read in physical pixels.
inline bool physicalCursor(POINT& at) {
    const auto was = SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE);
    const bool ok = GetCursorPos(&at) != 0;
    if (was) SetThreadDpiAwarenessContext(was);
    return ok;
}
} // namespace qmw
