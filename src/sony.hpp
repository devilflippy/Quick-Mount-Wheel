// QuickMountWheel : les manettes PlayStation. Vodka les lit lui-meme par HID, sans SDL : ViceHook ne les voit pas (essai du 26/12, 21 h 12, DualSense en USB).
// Ses propres lectures passent donc par ici, au retour : l'etat est copie pour la page et, panneau ouvert, la croix directionnelle, croix et rond sont
// caches au jeu. Le lecteur partage independant ouvre les manettes en lecture seule. Vibrations et gachettes restent a Vodka.
#pragma once
#include "manette.hpp"
#include "tenue.hpp"
#include "rejoue.hpp"

namespace sony {
struct Attributes { ULONG size; USHORT vendor, product, version; }; // HIDD_ATTRIBUTES
struct Pad { HANDLE handle; void* buffer; bool dualsense; };
inline Pad g_pads[8]{};
inline SRWLOCK g_lock = SRWLOCK_INIT;
inline manette::Raw g_raw{};
inline uint64_t g_at = 0;
inline volatile LONG64 g_block_at = 0;
inline volatile LONG g_reports = 0;
inline void block() { InterlockedExchange64(&g_block_at, (LONG64)GetTickCount64()); } // a redire a chaque image
inline uint32_t crc32(uint32_t c, const uint8_t* p, size_t n) { while (n--) { c ^= *p++; for (int i = 0; i < 8; ++i) c = c >> 1 ^ (c & 1 ? 0xEDB88320u : 0); } return c; }

// un rapport d'entree : rend l'etat, et cache les boutons de navigation si `hide`
inline bool report(uint8_t* b, DWORD n, bool dualsense, bool hide, manette::Raw& out) {
    if (!b || n < 10) return false;
    // Keep the existing panel filter consistent on both USB frames. As
    // with the independent reader, only the newest state reaches the UI.
    if (n == 128 && b[0] == 1) {
        if (b[64] != 1) return false;
        return report(b, 64, dualsense, hide, out) &&
               report(b + 64, 64, dualsense, hide, out);
    }
    uint8_t *axes, *keys, *left, *right; bool sum = false;
    if (dualsense && ((b[0] == 0x01 && n == 64) || (b[0] == 0x31 && n >= 78))) { // USB, ou Bluetooth complet
        axes = b + (b[0] == 0x31 ? 2 : 1); left = axes + 4; right = axes + 5; keys = axes + 7; sum = b[0] == 0x31;
    } else if (b[0] == 0x01 || (!dualsense && b[0] == 0x11 && n >= 78)) { // DualShock 4, ou Bluetooth simple
        axes = b + (b[0] == 0x11 ? 3 : 1); keys = axes + 4; left = axes + 7; right = axes + 8; sum = b[0] == 0x11;
    } else return false;
    const auto stick = [](uint8_t v, bool up) { const int s = ((int)v - 128) * 257; return (SHORT)std::fmax(-32767, std::fmin(32767, up ? -s : s)); };
    out = {};
    out.lx = stick(axes[0], false); out.ly = stick(axes[1], true); out.rx = stick(axes[2], false); out.ry = stick(axes[3], true);
    out.lt = *left; out.rt = *right;
    constexpr WORD kCross[] = {1, 1 | 8, 8, 8 | 2, 2, 2 | 4, 4, 4 | 1};
    if (const int d = keys[0] & 15; d < 8) out.buttons |= kCross[d];
    constexpr struct { int at; uint8_t bit; WORD to; } kKeys[] = {{0, 0x20, 0x1000}, {0, 0x40, 0x2000}, {0, 0x10, 0x4000}, {0, 0x80, 0x8000}, {1, 0x01, 0x0100}, {1, 0x02, 0x0200},
        {1, 0x20, 0x0010}, {1, 0x10, 0x0020}, {1, 0x40, 0x0040}, {1, 0x80, 0x0080}};
    for (const auto& k : kKeys) if (keys[k.at] & k.bit) out.buttons |= k.to;
    const LONG again = rejoue::now();
    const bool aim = tenue::aim_ours();
    if (hide || again || aim) {
        if (aim) axes[2] = axes[3] = 0x80;
        if (hide) keys[0] = (uint8_t)((keys[0] & 0x90) | 8);
        if (again) keys[1] = (uint8_t)(again == rejoue::pressed ? keys[1] | 0x02 : keys[1] & ~0x02);
        if (sum) { // en Bluetooth le rapport porte sa somme de controle
            const uint8_t head = 0xA1; const uint32_t c = ~crc32(crc32(~0u, &head, 1), b, 74);
            memcpy(b + 74, &c, 4);
        }
    }
    return true;
}
inline Pad* find(HANDLE h) { for (Pad& p : g_pads) if (p.handle && p.handle == h) return &p; return nullptr; }
inline void arrived(HANDLE h, DWORD n) {
    AcquireSRWLockExclusive(&g_lock);
    if (Pad* p = find(h); p && p->buffer) {
        manette::Raw r;
        const uint64_t now = GetTickCount64();
        if (report((uint8_t*)p->buffer, n, p->dualsense, g_block_at && (LONG64)now - g_block_at < 200, r)) g_raw = r, g_at = now, InterlockedIncrement(&g_reports);
        p->buffer = nullptr;
    }
    ReleaseSRWLockExclusive(&g_lock);
}
inline bool read(manette::Raw& r) { // faux si rien n'arrive plus
    AcquireSRWLockShared(&g_lock);
    r = g_raw; const bool fresh = g_at && GetTickCount64() - g_at < 1000;
    ReleaseSRWLockShared(&g_lock);
    return fresh;
}
using Ask = BOOLEAN(WINAPI*)(HANDLE, Attributes*);
using Read = BOOL(WINAPI*)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);
using Result = BOOL(WINAPI*)(HANDLE, LPOVERLAPPED, LPDWORD, BOOL);
using ResultEx = BOOL(WINAPI*)(HANDLE, LPOVERLAPPED, LPDWORD, DWORD, BOOL);
inline Ask g_ask = nullptr; inline Read g_read = nullptr; inline Result g_result = nullptr; inline ResultEx g_result_ex = nullptr;
inline BOOLEAN WINAPI ask(HANDLE h, Attributes* a) {
    const BOOLEAN ok = g_ask(h, a);
    const bool sense = ok && a && a->vendor == 0x054C && (a->product == 0x0CE6 || a->product == 0x0DF2);
    const bool shock = ok && a && a->vendor == 0x054C && (a->product == 0x05C4 || a->product == 0x09CC || a->product == 0x0BA0);
    static unsigned turn = 0;
    AcquireSRWLockExclusive(&g_lock);
    Pad* p = find(h);
    if (sense || shock) { if (!p) p = &g_pads[turn++ % 8]; *p = {h, nullptr, sense}; } else if (p) *p = {};
    ReleaseSRWLockExclusive(&g_lock);
    return ok;
}
inline BOOL WINAPI read_file(HANDLE h, LPVOID buffer, DWORD size, LPDWORD got, LPOVERLAPPED o) {
    bool ours = false;
    if (size >= 10 && size <= 1024) { // les vrais fichiers ne prennent pas le verrou longtemps
        AcquireSRWLockExclusive(&g_lock);
        if (Pad* p = find(h)) p->buffer = buffer, ours = true;
        ReleaseSRWLockExclusive(&g_lock);
    }
    const BOOL ok = g_read(h, buffer, size, got, o);
    // finie tout de suite sans attente : sinon GetOverlappedResult la rendra
    if (ours && ok && !o && got) { const DWORD e = GetLastError(); arrived(h, *got); SetLastError(e); }
    return ok;
}
inline BOOL WINAPI result(HANDLE h, LPOVERLAPPED o, LPDWORD got, BOOL wait) { const BOOL ok = g_result(h, o, got, wait); if (ok && got) arrived(h, *got); return ok; }
inline BOOL WINAPI result_ex(HANDLE h, LPOVERLAPPED o, LPDWORD got, DWORD ms, BOOL alert) { const BOOL ok = g_result_ex(h, o, got, ms, alert); if (ok && got) arrived(h, *got); return ok; }
inline bool install(HMODULE game) {
    if (g_ask) return true;
    // les lectures d'abord : la premiere manette reconnue est ainsi suivie des sa premiere lecture
    const bool a = tenue::swap(game, "GetOverlappedResult", (void*)&result, (void**)&g_result), b = tenue::swap(game, "GetOverlappedResultEx", (void*)&result_ex, (void**)&g_result_ex);
    return tenue::swap(game, "ReadFile", (void*)&read_file, (void**)&g_read) && (a || b) && tenue::swap(game, "HidD_GetAttributes", (void*)&ask, (void**)&g_ask);
}
} // namespace sony
