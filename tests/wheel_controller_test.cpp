#include "wheel_controller.hpp"
#include <cassert>
#include <cstdio>

struct ConnectedBeforeLoad {
    manette::Raw report{};
    bool plugged = true;
    void poll(manette::Samples& slots, ULONGLONG) {
        if (plugged) slots[1] = &report;
    }
};
bool observed = false;
int calls = 0;
bool observe(manette::Raw& r) {
    ++calls;
    r = {}; r.buttons = 0x104;
    return observed;
}
manette::Raw xbox{};
BOOL host(manette::Raw* r) {
    *r = xbox;
    return TRUE;
}

int main() {
    using namespace manette;
    ControllerInput<WheelSonyReader<ConnectedBeforeLoad>> reader{};
    reader.sony.observed = observe;
    auto& usb = reader.sony.devices;
    auto& state = reader.state;
    auto& pad = state.pad;
    unsigned char bytes[64] = {1,128,128,128,128,0,0,0,8,1}; // USB L1
    assert(decode(Sony::dualSense,bytes,sizeof bytes,usb.report));
    reader.poll(false); // Vodka opened the DualSense before this mod, ViceHook sees no pad
    assert(pad.down(LB) && state.playstation && !reader.sony.viaVodka && !calls);
    reader.readHost = host;
    xbox.buttons = 0x104;
    bytes[8] = 2; // D-pad right
    assert(decode(Sony::dualSense,bytes,sizeof bytes,usb.report));
    reader.poll(true);
    assert(pad.down(Right) && !pad.down(Left) && pad.moved);
    reader.poll(true);
    assert(!pad.moved);
    observed = true;
    usb.plugged = false;
    reader.poll(true); // the old observer still has stale L1, and Xbox is active
    assert(state.lost && !pad.there && !calls);
    reader.poll(false);
    assert(pad.down(LB) && pad.down(Left) && !state.playstation);
    usb.plugged = true;
    reader.poll(true); // Xbox wheel open
    assert(pad.down(Left) && !state.playstation);
    xbox = {};
    reader.poll(true);
    assert(!pad.held);
    reader.poll(false);
    assert(pad.down(Right) && state.playstation);
    reader.enabled = false;
    reader.poll(true);
    assert(!pad.there);
    WheelSonyReader<ConnectedBeforeLoad> fallback{};
    fallback.observed = observe;
    fallback.devices.plugged = false;
    Samples slots{};
    fallback.poll(slots,100);
    assert(fallback.viaVodka && calls == 1 && slots[1]->buttons == 0x104);
    fallback.devices.plugged = true;
    fallback.poll(slots,200);
    assert(!fallback.viaVodka && calls == 1);
    std::puts("QMW pre-connected DualSense, XInput, lock, loss, replug and Vodka fallback OK");
}
