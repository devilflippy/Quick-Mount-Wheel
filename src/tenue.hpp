// QuickMountWheel : la touche de la roue gardee « tenue » pour le jeu pendant qu'un nom s'ecrit, sans rien envoyer au clavier de Windows.
// Le programme du jeu lit ses touches par GetAsyncKeyState : seule son entree a lui dans la table d'imports passe par ici.
// La reponse tombe d'elle-meme si la page ne donne plus signe de vie une demi-seconde (chargement, pause, arret du module).
#pragma once
#include <windows.h>
#include <cstring>
#pragma comment(lib, "user32.lib")

namespace tenue {
using Read = SHORT(WINAPI*)(int);
inline Read g_next = nullptr;
inline volatile LONG g_key = 0;
inline volatile LONG64 g_beat = 0;
inline bool on() { return g_key && (LONG64)GetTickCount64() - g_beat < 500; }
inline volatile LONG g_second = 0; // essai automatique : une autre touche tenue
inline SHORT WINAPI answer(int vk) { const SHORT r = g_next(vk); return (vk == g_key && on()) || (vk && vk == g_second) ? (SHORT)(r | 0x8000) : r; }
inline void hold(int vk) { InterlockedExchange64(&g_beat, (LONG64)GetTickCount64()); InterlockedExchange(&g_key, vk); } // a redire a chaque image
inline bool g_pinned = false; // essai automatique : la touche reste tenue
inline void drop() { if (!g_pinned) InterlockedExchange(&g_key, 0); }
inline bool ready() { return g_next != nullptr; }
// remplace une entree de la table d'imports du programme ; rend l'ancienne
inline void* swap(HMODULE game, const char* wanted, void* mine, void** next) {
    BYTE* base = (BYTE*)game;
    const auto* nt = (const IMAGE_NT_HEADERS*)(base + ((const IMAGE_DOS_HEADER*)base)->e_lfanew);
    const auto& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress) return nullptr;
    for (auto* d = (const IMAGE_IMPORT_DESCRIPTOR*)(base + dir.VirtualAddress); d->Name; ++d) {
        if (!d->OriginalFirstThunk) continue;
        auto* name = (const IMAGE_THUNK_DATA*)(base + d->OriginalFirstThunk);
        auto* slot = (IMAGE_THUNK_DATA*)(base + d->FirstThunk);
        for (; name->u1.AddressOfData; ++name, ++slot) {
            if (IMAGE_SNAP_BY_ORDINAL(name->u1.Ordinal)) continue;
            if (strcmp((const char*)((const IMAGE_IMPORT_BY_NAME*)(base + name->u1.AddressOfData))->Name, wanted)) continue;
            DWORD old;
            if (!VirtualProtect(&slot->u1.Function, sizeof(void*), PAGE_READWRITE, &old)) return nullptr;
            void* was = (void*)slot->u1.Function;
            // l'ancienne d'abord : un autre fil peut appeler la notre des qu'elle est posee
            InterlockedExchangePointer(next, was);
            InterlockedExchangePointer((void**)&slot->u1.Function, mine);
            VirtualProtect(&slot->u1.Function, sizeof(void*), old, &old);
            return was;
        }
    }
    return nullptr;
}
inline bool install(HMODULE game) { return g_next || swap(game, "GetAsyncKeyState", (void*)&answer, (void**)&g_next); }

// La molette, gardee hors du jeu tant que la page est ouverte : le guet de la souris l'avale, et la lecture brute du jeu n'en voit rien
using Raw = UINT(WINAPI*)(HRAWINPUT, UINT, LPVOID, PUINT, UINT);
inline Raw g_raw = nullptr;
inline volatile LONG64 g_wheel_at = 0; // dernier signe de vie de la page ; 0 : la molette est au jeu
inline volatile LONG g_wheel_turn = 0;
inline bool wheel_ours() { return g_wheel_at && (LONG64)GetTickCount64() - g_wheel_at < 500; }
inline void take_wheel() { InterlockedExchange64(&g_wheel_at, (LONG64)GetTickCount64()); }
inline void give_wheel() { InterlockedExchange64(&g_wheel_at, 0); InterlockedExchange(&g_wheel_turn, 0); }
// Au coffre, le jeu garde sa propre selection libre derriere la page : le stick droit et la souris (que Vodka lit par la place du curseur, tenu au centre)
// la deplacent, d'ou un nom et une fiche d'une autre arme (film de DevilFlippy, 27/12, 15 h 41). Les deux sont alors gardes hors du jeu ; signe de vie a chaque image.
inline volatile LONG64 g_aim_at = 0;
inline bool aim_ours() { return g_aim_at && (LONG64)GetTickCount64() - g_aim_at < 500; }
inline void take_aim() { InterlockedExchange64(&g_aim_at, (LONG64)GetTickCount64()); }
inline void give_aim() { InterlockedExchange64(&g_aim_at, 0); }
inline bool cursor_held() { // cache, ou enferme dans quelques pixels : un curseur libre n'est jamais retenu
    RECT c{}; CURSORINFO i{sizeof i};
    return (GetClipCursor(&c) && c.right - c.left <= 4 && c.bottom - c.top <= 4) || (GetCursorInfo(&i) && !(i.flags & CURSOR_SHOWING));
}
inline void quiet(RAWINPUT& r) {
    if (r.header.dwType != RIM_TYPEMOUSE) return;
    if (aim_ours()) r.data.mouse.lLastX = r.data.mouse.lLastY = 0; // au coffre, la souris deplacait aussi la selection du jeu : mauvais nom, mauvaise fiche (captures de DevilFlippy, 15 h 29)
    if (!(r.data.mouse.usButtonFlags & (RI_MOUSE_WHEEL | RI_MOUSE_HWHEEL))) return;
    r.data.mouse.usButtonFlags &= ~(RI_MOUSE_WHEEL | RI_MOUSE_HWHEEL); r.data.mouse.usButtonData = 0;
}
inline UINT WINAPI raw(HRAWINPUT h, UINT what, LPVOID data, PUINT size, UINT header) {
    const UINT n = g_raw(h, what, data, size, header);
    if (data && what == RID_INPUT && n != (UINT)-1 && n >= sizeof(RAWINPUTHEADER) + sizeof(RAWMOUSE) && wheel_ours()) quiet(*(RAWINPUT*)data);
    return n;
}
// TrueKeys lit la souris par son propre appel, hors des imports de Vodka : l'appel d'user32 vers win32u est donc detourne, dans ce programme seulement
inline bool install_raw() { return !g_raw && swap(GetModuleHandleW(L"user32.dll"), "NtUserGetRawInputData", (void*)&raw, (void**)&g_raw); }
inline bool install_wheel(HMODULE game) { return g_raw || swap(game, "GetRawInputData", (void*)&raw, (void**)&g_raw); }
// Faut-il encore tenir ? Le nom fini, le panneau reste ouvert jusqu'a sa fermeture, ou jusqu'a ce que la vraie touche reprenne la main.
struct Keeper {
    bool keep = false; uint64_t alive = 0;
    bool step(bool naming, bool open, bool really_down, bool moved, uint64_t now) {
        if (naming && !keep) keep = true, alive = now;
        if (moved) alive = now;
        if (keep && ((!naming && (really_down || !open)) || now - alive > 60000)) keep = false; // une minute sans rien : la roue se ferme
        return keep;
    }
};
} // namespace tenue
