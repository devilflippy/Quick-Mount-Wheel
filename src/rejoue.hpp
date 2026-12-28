// Quick Mount Wheel : RB / R1 redonne au jeu une fois la page rendue, pour passer a OBJETS d'un seul appui. Le bouton est d'abord cache, puis donne
// comme enfonce : le jeu voit un appui neuf. L'ordre s'eteint seul apres 300 ms.
#pragma once
#include <windows.h>
#include "manette.hpp"
#include "tenue.hpp"

namespace rejoue {
enum { none, hidden, pressed };
inline volatile LONG g_what = none;
inline volatile LONG64 g_at = 0;
inline void ask(LONG what) { InterlockedExchange64(&g_at, (LONG64)GetTickCount64()); InterlockedExchange(&g_what, what); }
inline LONG now() { return g_what && (LONG64)GetTickCount64() - g_at < 300 ? g_what : none; }
struct State { DWORD packet; manette::Raw pad; };
using Get = DWORD(WINAPI*)(DWORD, State*);
inline Get g_get = nullptr;
inline DWORD WINAPI get(DWORD i, State* s) {
    const DWORD r = g_get(i, s);
    if (const LONG n = now(); n && !r && s) { s->pad.buttons = (WORD)(n == pressed ? s->pad.buttons | 0x0200 : s->pad.buttons & ~0x0200); s->packet += 0x10000 * n; } // autre numero : etat change
    if (!r && s && tenue::aim_ours()) s->pad.rx = s->pad.ry = 0;
    return r;
}
} // namespace rejoue
