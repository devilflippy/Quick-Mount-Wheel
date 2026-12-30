// SPDX-FileCopyrightText: 2026 DevilFlippy
// SPDX-License-Identifier: GPL-3.0-only
// Quick Mount Wheel : le cercle de la roue sans ses deux bouts de trait. Module VISE a part : le ViceHook.dll fourni par VISE refuse tous les
// accrochages (334 essais sur 334 le 26/12), l'interface de VISE les permet. Tout est dans anneau.hpp.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "vise.hpp"
#include "anneau.hpp"
namespace {
const vise_host_api_v1* g_api = nullptr;
vise_handle_t g_hook{};
int64_t opened(void* self, const char* name, bool only_read) {
    const LONG before = anneau::g_served;
    const int64_t r = anneau::open(self, name, only_read);
    if (anneau::g_served == 1 && before == 0) (void)vise::Host(g_api).log(VISE_LOG_INFO, "Quick Mount Wheel : trace du cercle en place");
    return r;
}
}
VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info) {
    const vise::Host api(host);
    if (const auto s = api.check(); s != VISE_OK) return s;
    if (const auto s = vise::fill_info(info, "Quick Mount Wheel (cercle)", "1.0", "DevilFlippy"); s != VISE_OK) return s;
    g_api = host;
    static const uint8_t start[] = {0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x20}; // une autre version du jeu : rien n'est change
    const auto s = api.register_hook<int64_t(void*, const char*, bool)>(anneau::kOpen, &opened, &anneau::g_open, &g_hook, start);
    (void)api.log(s == VISE_OK ? VISE_LOG_INFO : VISE_LOG_WARN, s == VISE_OK ? "Quick Mount Wheel : cercle suivi" : "Quick Mount Wheel : cercle laisse tel quel");
    return VISE_OK;
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1*) {}
