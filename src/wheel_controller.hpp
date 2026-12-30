#pragma once
#include "controller_hid.hpp"

// Read pre-connected controllers even when Vodka opened them before this ASI.
// Retain the old Vodka observation path only when shared HID is unavailable.
// Do not use the last cached observation as a fresh input after a disconnect.
template<class Devices = manette::SonyReader>
struct WheelSonyReader {
    Devices devices{};
    bool (*observed)(manette::Raw&) = nullptr;
    manette::Raw sample{};
    ULONGLONG resumeAfter = 0;
    bool viaVodka = false;
    void poll(manette::Samples& inputs, ULONGLONG now) {
        viaVodka = false;
        devices.poll(inputs,now);
        for (size_t i = 1; i < inputs.size(); ++i) {
            if (inputs[i]) {
                resumeAfter = now + 1000; // freshness limit of sony::read
                return;
            }
        }
        if (now >= resumeAfter && observed && observed(sample)) {
            viaVodka = true;
            inputs[1] = &sample;
        }
    }
};
