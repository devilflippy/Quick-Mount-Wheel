#pragma once
#include "roue.hpp"
#include "page.hpp"
#include "icones.hpp"
#include <string_view>

namespace slot_icons {
enum class State : unsigned { fitted, available, locked };
enum Shape : unsigned { reflex, iron, brake, angled, torch, curved, can, vertical, straight, scope, holo, choke, handstop, drum,
    barrel, stock, stocklight, pistolgrip, handguard, railguard, forend, trigger, receiver, frame, slide, handle, furniture, engraving, count }; // from barrel on: the second page, at the trunk
inline constexpr const char* names[] = {"reflex","iron","brake","angled","torch","curved","can","vertical","straight","scope","holo","choke","handstop","drum",
    "barrel","stock","stocklight","pistolgrip","handguard","railguard","forend","trigger","receiver","frame","slide","handle","furniture","engraving"};
static_assert(std::size(names)==count && roue::kKinds==6 && roue::kFamilies==18);
inline constexpr const char* modes[]={"fitted","available","locked"};
struct Glass { float center, diameter; };
constexpr Glass glass(Shape form) {
    if(form==scope)return {58,44};
    if(form==holo)return {50,33};
    return {47,28};
}
inline constexpr uint64_t native[] = {page::kSight, page::kSight, page::kMuzzle, page::kGrip, page::kAccessory, page::kMagazine};
// A Vatra has two accessory mounts, and a Fairview FF-SR has two sight slots.
// Match the actual hover target, otherwise use the first usable slot as aim() does.
// kind: what each of the six places holds, -1 when the second page has nothing there (the first page keeps its six).
struct Selection {
    int index[roue::kKinds];
    int kind[roue::kKinds];
    void update(const roue::Wheel& wheel) {
        std::fill_n(index,roue::kKinds,-1);
        for(int cell=0;cell<roue::kKinds;++cell)kind[cell]=wheel.page?-1:cell;
        for(int i=0;i<int(wheel.spots.size());++i) {
            const auto& spot=wheel.spots[i];
            if(spot.page()!=wheel.page)continue;
            kind[spot.cell()]=spot.kind;
            if(spot.nothing())continue;
            auto& current=index[spot.cell()];
            if(current<0 || i==wheel.hover)current=i;
        }
    }
};

// choices already excludes missing purchases, wrong handguards and shop-only adapters.
// A fixed part with only itself in choices cannot be changed. Zero means remove.
inline State classify(const roue::Spot& s, uint32_t viewed, bool stowed=false) {
    bool editable=false, listed=viewed==s.on;
    for (auto v:s.choices) {
        editable |= v!=s.kept;
        listed |= v==viewed;
    }
    if (!editable || !listed) return State::locked;
    return viewed && viewed==s.kept && !stowed ? State::fitted : State::available;
}

inline Shape shape(int kind, std::string_view n) {
    auto has=[&](std::string_view p){return n.find(p)!=n.npos;};
    switch(kind){
    case 0: return has("Zoom")?scope:has("Holo")?holo:reflex;
    case 1: return iron;
    case 2: return has("Suppressor")?can:has("Choke")||has("Thread Cap")?choke:brake;
    case 3: return has("Handstop")?handstop:has("Tactical")?vertical:angled;
    case 4: return torch;
    case 6: return barrel;
    case 7: return has("Light")||has("Modular")||has("Removed")?stocklight:stock;
    case 8: return pistolgrip;
    case 9: return has("Tactical")?railguard:handguard;
    case 10: return forend;
    case 11: return receiver;
    case 12: return frame;
    case 13: return slide;
    case 14: return trigger;
    case 15: return handle;
    case 16: return furniture;
    case 17: return engraving;
    default: return has("100-Round")||has("200-Round")?drum:has("20-Round")||n.starts_with("5-Round")||
             n.starts_with("7-Round")||n.starts_with("8-Round")||n.starts_with("1")?straight:curved;
    }
}
struct Texture {
    int id=-2; // -2 unseen, -1 absent
    bool live=false;
};
inline Texture cache[count][3];
inline bool enabled=true;
inline int image(Shape form, State state){
    if ((!enabled && form<barrel) || !icones::g_create || !icones::g_draw || icones::g_folder.empty()) return -1; // the game has no picture for the second page
    auto& t=cache[form][unsigned(state)];
    if(t.id==-2){
        t.id=-1;
        const std::string file=std::string(names[form])+"-"+modes[unsigned(state)]+".png";
        const std::wstring path=modfiles::icon(icones::g_folder,L"\\states\\"+std::wstring(file.begin(),file.end()));
        char utf8[MAX_PATH*3];
        if(GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES &&
            WideCharToMultiByte(CP_UTF8,0,path.c_str(),-1,utf8,sizeof utf8,nullptr,nullptr)){
            int id=icones::g_create(utf8);
            if(id>=0)t.id=id;
        }
    }
    if(t.id>=0 && !t.live){
        if(icones::g_preload)icones::g_preload(&t.id,1);
        t.live=true;
    }
    return t.id;
}
// ViceHook decodes queued textures before it paints its next frame, so asking for them as the page opens leaves the cards
// empty for a few frames. Called while the normal wheel is shown, a few per tick. True once everything has been asked for.
// The second page is only asked for at the trunk, so it costs no memory elsewhere.
inline bool warm(int budget, bool workshop=false){
    if(!icones::g_create || !icones::g_draw || icones::g_folder.empty())return true;
    for(unsigned i=enabled?0u:unsigned(barrel);i<(workshop?unsigned(count):unsigned(barrel));++i)for(unsigned j=0;j<3;++j){
        const auto& t=cache[i][j];
        if(t.live || t.id==-1)continue;
        if(budget--<=0)return false;
        image(Shape(i),State(j));
    }
    return true;
}
inline void drop(){
    if(!icones::g_release)return;
    for(auto& row:cache)for(auto& t:row)if(t.live){
        icones::g_release(t.id);
        t.live=false;
    }
}
struct Visual {
    State state=State::locked;
    Shape form=reflex;
    int texture=-1;
    int reticle=-1;
    uint64_t picture=0;
};
inline Visual resolve(int kind, State state, std::string_view label, bool focus){
    const auto form=shape(kind,label);
    Visual v{state,form,image(form,state)};
    // Native cards accept a picture key but have no verified three-way tint.
    // The game hides the focused weapon's card while its stats are open.
    if(v.texture<0 && !focus && kind<roue::kKinds){
        v.picture=native[kind];
        if(!kind && state==State::fitted){
            if(label.find("Flexor 2×")!=label.npos)v.picture=0x77F90F565FB609EE;
            else if(label.find("Flexor 3×")!=label.npos)v.picture=0xC0B7035347B596C0;
            else if(label.find("3-9")!=label.npos || label.find("3–9")!=label.npos)v.picture=0x697930189205A34F;
        }
    }
    return v;
}
}
