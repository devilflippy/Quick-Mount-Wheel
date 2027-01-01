// Controle hors du jeu de page.hpp : une fausse image du jeu, avec la table des objets, la racine, les 8 cartes et la table des images.
#include "cursor_position.hpp"
#include "anneau.hpp"
#include "sony.hpp"
#include "page.hpp"
#include "arme3d.hpp"
#include "effets.hpp"
#include "jauges.hpp"
#include "roue.hpp"
#include "slot_icons.hpp"
#include "memoire.hpp"
#include "prereglages.hpp"
#include "tenue.hpp"
#include <cstdio>
#pragma warning(disable : 4456) // noms repris dans un bloc
int bad = 0, told = 0;
#define OK(x) do { if (!(x)) ++bad, printf("ECHEC ligne %d : %s\n", __LINE__, #x); } while (0)
template <class T> void w(uint64_t at, T v) { memcpy((void*)at, &v, sizeof v); }
#include "langue.hpp"
#include "dessin.hpp"
#include <cassert>
void languages() {
    using namespace langue;
    const auto must = [](bool good, const char* what) { if (!good) { printf("LANGUE FAUX : %s\n", what); exit(1); } };
    { // le cercle sans les bouts de trait, sur la mise en page extraite du jeu si elle est la
        const std::string four = "M200.331 915.691C1 2 3 4ZM342.798 31.3647C1 2ZM36.4658 327.121C1ZM684.798 30.4C2Z";
        must(anneau::arcs(four, false) == "M342.798 31.3647C1 2ZM684.798 30.4C2Z" && anneau::arcs(four, true) == "M200.331 915.691C1 2 3 4ZM36.4658 327.121C1Z", "arcs de gauche a part");
    }
    { // manette PlayStation : rapports USB et Bluetooth
        uint8_t u[64] = {1, 128, 128, 255, 128, 0, 200, 0, 0x28, 0x01}; manette::Raw r;
        must(sony::report(u, 64, true, false, r) && r.buttons == 0x1100 && r.rt == 200 && r.rx == 32639 && u[8] == 0x28, "DualSense USB : croix, L1, R2, stick droit");
        must(sony::report(u, 64, true, true, r) && r.buttons == 0x1100 && u[8] == 0x08 && u[9] == 1, "croix cachee au jeu, L1 garde");
        uint8_t pair[128]{};
        memcpy(pair, u, 64); memcpy(pair + 64, u, 64);
        pair[8] = 0x26; pair[64 + 8] = 0x42;
        must(sony::report(pair,128,true,true,r) && r.buttons==0x2108 &&
             pair[8]==8 && pair[64+8]==8 && pair[9]==1 && pair[64+9]==1, "DualSense USB : deux rapports, dernier etat, double filtrage");
        pair[64]=0; pair[8]=0x26;
        must(!sony::report(pair,128,true,true,r) && pair[8]==0x26, "DualSense USB : lot incomplet ignore");
        uint8_t w[78] = {0x31, 0, 128, 128, 128, 128, 0, 0, 0, 0x46}; w[74] = 9;
        must(sony::report(w, 78, true, true, r) && r.buttons == 0x2004 && w[9] == 0x08 && w[74] != 9, "DualSense Bluetooth : rond et gauche");
        uint8_t d[64] = {1, 128, 128, 128, 128, 0x88, 0x02, 0, 40, 90};
        must(sony::report(d, 64, false, false, r) && r.buttons == 0x8200 && r.lt == 40 && r.rt == 90, "DualShock 4 USB");
        must(~sony::crc32(~0u, (const uint8_t*)"123456789", 9) == 0xCBF43926, "somme de controle");
    }
    must(of_game(joaat("fr"), "de") == "fr" && of_game(joaat("en-us"), "fr") == "en" && of_game(joaat("jp"), "fr") == "ja", "langue du jeu");
    must(of_game(joaat("br"), "fr") == "pt-br" && of_game(joaat("mx"), "fr") == "es-mx" && of_game(joaat("zh-tw"), "fr") == "zh-tw", "langues voisines");
    must(of_game(12345, "it") == "it", "langue inconnue : celle de Windows");
    must(files("pt-br") == std::vector<std::string>{"pt-br", "pt"} && files("pt") == std::vector<std::string>{"pt", "pt-br"} && files("fr").size() == 1, "fichiers pt");
    must(files("zh-tw") == std::vector<std::string>{"zh-tw", "zh", "zh-cn"} && files("es-mx") == std::vector<std::string>{"es-mx", "es"}, "fichiers zh, es");
    must(plain("pt-br") && !plain("../x") && !plain(""), "code");
    must(dessin::capitals("épée ß łódź żółć ĺ Привет ёж ×1") == "ÉPÉE ß ŁÓDŹ ŻÓŁĆ Ĺ ПРИВЕТ ЁЖ ×1", "capitales");
    must(dessin::capitals("消音器") == "消音器", "chinois");
}
void mouseOptions() {
    char dir[MAX_PATH]{}, file[MAX_PATH]{};
    const DWORD count = GetTempPathA(MAX_PATH, dir);
    assert(count && count < MAX_PATH && GetTempFileNameA(dir, "qmw", 0, file));
    touches::Keys k;
    const auto load = [&] { k.load(file, GetKeyboardLayout(0)); };
    load();
    assert(k.mouse && k.of[touches::precedent].empty() && k.of[touches::suivant].empty());
    assert(k.mouseSensitivity == 100);
    for (auto v : {0, 24, 25, 100, 200, 1000, 1001}) {
        assert(WritePrivateProfileStringA("Options.Controls.Mouse","MouseSensitivity",std::to_string(v).c_str(),file));
        load();
        assert(k.mouseSensitivity == (v >= 25 && v <= 1000 ? v : 100));
    }
    assert(WritePrivateProfileStringA("Touches","Souris","0",file));
    load(); assert(!k.mouse);
    assert(WritePrivateProfileStringA("Options.Controls.Mouse","Souris","1",file));
    load(); assert(k.mouse);
    assert(WritePrivateProfileStringA("Options.Controls.Mouse","Souris","0",file));
    assert(WritePrivateProfileStringA("Touches","Precedent","WheelUp",file));
    assert(WritePrivateProfileStringA("Touches","Suivant","WheelDown",file));
    load();
    assert(!k.mouse && k.of[touches::precedent] == std::vector<int>{touches::kWheelUp});
    assert(k.of[touches::suivant] == std::vector<int>{touches::kWheelDown});
    assert(DeleteFileA(file));
    puts("Mouse settings OK: default, legacy, overrides and wheel bindings");
}
void mouseTravel() { // around the centre, then from one side to the other
    using qmw::WheelPointer;
    const auto step = [](WheelPointer& p, float dx, float dy, int percent = 100) { p.step(dx, dy, 0, 0, true, true, percent); };
    for (const int percent : {50, 100, 200}) {
        WheelPointer p;
        int first = 0, back = 0;
        while (!p.active() && first < 2000) step(p, 1, 0, percent), ++first;
        step(p, 5000, 0, percent);
        while ((!p.active() || p.x > 0) && back < 3000) step(p, -1, 0, percent), ++back;
        assert(std::abs(first - 175*100/percent) <= 1 && std::abs(back - 425*100/percent) <= 1);
        printf("Mouse at %d%%: %d px from the centre, %d px across\n", percent, first, back);
    }
    WheelPointer p;
    step(p, 300, 0); step(p, -60, 20); step(p, 0, 0);
    assert(p.active() && p.x > 0);                                             // recoil keeps the slot
    p.step(99, 99, 0, 0, true, false, 100); assert(!p.active());               // mouse off
    p.step(99, 99, -1, 0, false, false, 100); assert(p.active() && p.stick && p.x == -1 && p.y == 0);
    step(p, 0, 200); assert(p.active() && !p.stick && p.x == 0 && p.y > 0);    // back to the mouse, from the centre
}
void mouseLikeGame() { // recorded in the game's own wheel without the mod: movement, then the slot the game showed
    struct Row { int dx, dy, slot; };
    const std::vector<std::vector<Row>> wheels = {
        {{0,0,2},{-6,-2,2},{-18,-3,2},{-36,-2,2},{-47,-2,2},{-53,-1,2},{-58,-2,2},{-73,-3,2},{-45,-1,6},{-93,-1,6},{-83,0,6},{-55,-1,6},
         {-42,-1,6},{-16,-1,6},{-4,-1,6},{-1,0,6},{-1,0,6},{-1,0,6},{-3,-1,6},{-2,0,6},{-1,0,6},{-1,0,6}},
        {{0,0,2},{1,0,2},{1,0,2},{0,-1,2},{1,0,2},{-13,-6,2},{-30,-9,2},{-38,-7,2},{-50,-6,2},{-73,-4,2},{-64,0,2},{-39,1,6},{-72,7,6},
         {-66,8,6},{-48,7,6},{-43,5,6},{-31,3,6},{-22,1,6},{-6,0,6},{-1,0,6},{-1,0,6}},
        {{0,0,6},{-1,0,6},{-5,-1,6},{-16,-3,6},{-39,-2,6},{-54,0,6},{-66,3,6},{-93,7,6},{-94,10,6},{-79,7,6},{-56,4,6},{-32,2,6},
         {-4,0,6},{7,0,6},{28,0,6},{69,-3,6},{92,-8,6},{143,-14,6},{113,-8,6},{99,-3,6},{38,0,2},{33,0,2},{-2,0,2},{-15,-2,2},{-40,-5,2},
         {-83,-8,2},{-112,-4,2},{-142,0,2},{-116,3,2},{-107,6,2},{-43,3,6},{-31,3,6},{-2,1,6}},
        {{0,0,2},{5,19,2},{18,47,2},{43,95,2},{40,87,2},{27,74,2},{21,55,3},{17,46,3},{3,17,3},{0,1,3},{0,0,4}},
        {{0,0,2},{0,-1,2},{0,-1,2},{1,-1,2},{0,-2,2},{0,-1,2},{1,-1,2},{0,-1,2},{0,-1,2},{1,-1,2},{0,-1,2},{1,-2,2},{0,-1,2},{1,-1,2},
         {0,-2,2},{0,-1,2}},
        {{0,0,2},{-1,1,2},{-4,1,2},{-7,1,2},{-10,2,2},{-10,3,2},{-6,2,2},{-1,1,2},{-1,0,2},{-1,1,2},{0,2,2},{-2,8,2},{-1,16,2},{1,34,2},
         {4,66,2},{3,50,2},{7,69,2},{7,44,4},{12,62,4},{16,67,4},{10,35,4},{5,18,4},{2,6,4},{1,0,4},{0,-1,4}},
        {{0,0,4},{-9,-1,4},{-19,-2,4},{-50,-2,4},{-54,0,4},{-78,5,4},{-104,6,4},{-75,3,6},{-127,1,6},{-93,3,6},{-46,1,6},{-8,0,6},
         {2,0,6},{27,-5,6},{60,-16,6},{64,-18,6},{73,-19,6},{72,-19,6},{67,-21,6},{58,-20,6},{35,-12,6},{7,-2,1},{1,0,1},{1,-2,1},
         {3,-13,1},{4,-33,1},{0,-38,1},{-10,-38,1},{-20,-31,1},{-30,-27,1},{-49,-27,1},{-54,-17,1},{-42,-9,0},{-63,-8,0},{-82,-5,0},
         {-26,-1,7},{-42,1,7},{-21,3,7},{-11,2,7},{-13,4,7},{-11,6,7},{-19,10,7},{-15,10,7},{-14,11,7},{-25,21,7},{-18,18,6},{-33,36,6},
         {-32,45,6},{-10,27,6},{-3,22,6},{2,15,6},{3,14,6},{2,6,6},{2,3,5},{3,6,5},{2,1,5},{0,1,5},{0,-1,5},{-1,-2,5},{-3,-3,5},{-4,-2,5},
         {-4,-3,5},{-7,-6,5},{-10,-10,5},{-8,-9,5},{-6,-14,5},{-4,-11,6},{-4,-26,6},{8,-50,6},{17,-34,6},{45,-54,6},{54,-45,6},{39,-26,7},
         {84,-44,7},{33,-13,0},{35,-10,0},{28,-4,0},{26,4,0},{39,11,0},{34,11,1},{60,20,1},{86,32,1},{59,30,1},{45,35,1},{20,25,2},
         {11,43,2},{-8,34,2},{-19,27,2},{-45,37,2},{-29,16,3},{-95,28,3},{-64,2,3},{-38,-4,4},{-60,-15,4},{-31,-15,5},{-28,-19,5},
         {-15,-15,5},{-9,-9,5},{-6,-9,5},{-3,-7,5},{-4,-10,5},{-2,-6,5},{-3,-8,5},{-2,-9,5},{-2,-7,6},{-5,-11,6},{-8,-16,6},{-9,-14,6},
         {-12,-12,6},{-16,-12,6},{-15,-9,6},{-19,-7,6},{-12,-2,6},{-4,-1,6},{-2,0,6},{-1,1,6},{-1,1,6},{-1,0,6}},
        {{0,0,6},{-1,-1,6},{-3,-1,6},{-6,-2,6},{-18,-3,6},{-28,-4,6},{-38,-3,6},{-59,-3,6},{-62,-1,6},{-71,0,6},{-53,0,6},{-43,0,6},
         {-36,-1,6},{-27,0,6},{-21,0,6},{-10,0,6},{-6,0,6},{-3,0,6},{-1,0,6},{-2,0,6},{-1,0,6},{-1,0,6},{-3,0,6},{-3,0,6},{-6,-1,6},
         {-6,0,6},{-5,0,6},{-5,-1,6},{-2,0,6},{-2,0,6},{-1,-1,6},{-1,0,6}},
        {{0,0,6}},
        {{0,0,6},{0,2,6},{-2,27,6},{2,54,6},{13,70,6},{11,81,6},{6,60,6},{3,35,4},{2,33,4},{1,20,4},{0,2,4}},
        {{0,0,4}}};
    int total = 0, wrong = 0;
    for (const auto& rows : wheels) {
        qmw::WheelPointer p;
        int now = rows[0].slot, late[2] = {now, now}; // the game shows its choice two frames later
        for (const Row& r : rows) {
            p.step(float(r.dx), float(r.dy), 0, 0, true, true, 100);
            if (p.active()) now = int(std::lround(std::atan2(p.x, -p.y) / .78539816f) + 8) % 8;
            ++total; wrong += late[0] != r.slot;
            late[0] = late[1]; late[1] = now;
        }
    }
    printf("Mouse like the game: %d of %d samples differ\n", wrong, total);
    assert(wrong <= 14);
}
void cursorScale() { // the hook speaks in physical pixels, whatever the scale of the calling thread
    const auto before = SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_UNAWARE);
    bool same = false;
    POINT ours{}, physical{}, virtualised{};
    for (int i = 0; i < 50 && !same; ++i) { // the real mouse may move between two reads
        if (!qmw::physicalCursor(ours)) break;
        GetCursorPos(&virtualised);
        assert(AreDpiAwarenessContextsEqual(GetThreadDpiAwarenessContext(), DPI_AWARENESS_CONTEXT_UNAWARE));
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE);
        GetCursorPos(&physical);
        SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_UNAWARE);
        same = ours.x == physical.x && ours.y == physical.y;
    }
    SetThreadDpiAwarenessContext(before);
    assert(same);
    printf("Cursor OK: physical %ld,%ld, seen by an unaware program %ld,%ld\n", ours.x, ours.y, virtualised.x, virtualised.y);
}
void slotNavigation() {
    roue::Wheel wheel;
    assert(!wheel.cycle_slot(1));
    for (int kind : {0, 1, 2, 3, 4, 5}) {
        roue::Spot s;
        s.kind = kind;
        if (kind != 2) { s.choices = {81, 92}; s.kept = 81; }
        wheel.spots.push_back(s);
    }
    wheel.hover = 0;
    wheel.spots[0].pick = 1;
    assert(!wheel.cycle_slot(0) && wheel.spots[0].pick == 1);
    for (int i : {4, 3, 5, 1, 0}) assert(wheel.cycle_slot(1) && wheel.hover == i);
    assert(wheel.spots[0].pick == 0 && wheel.spots[0].kept == 81);
    for (int i : {1, 5, 3, 4, 0}) assert(wheel.cycle_slot(-1) && wheel.hover == i);
    wheel.spots.resize(1);
    assert(!wheel.cycle_slot(1) && wheel.hover == 0);
    wheel.spots[0].choices.clear();
    assert(!wheel.cycle_slot(-1));
    puts("Slot selection OK: both directions, wrap, preview reset and empty slots");
}
void pads() {
    using namespace manette;
    const auto must = [](bool good, const char* what) { if (!good) { printf("MANETTE FAUX : %s\n", what); exit(1); } };
    Pad p; Raw r{};
    p.read(nullptr); must(!p.there && !p.moved, "absente");
    r.buttons = 0x1000 | 0x0100; p.read(&r); must(p.down(A) && p.down(LB) && !p.down(B) && p.moved, "A et LB");
    p.read(&r); must(!p.moved, "tenus, rien de neuf");
    r = {}; r.rt = 80; p.read(&r); must(!p.down(RT), "gachette a 30 %");
    r.rt = 110; p.read(&r); must(p.down(RT), "gachette a 43 %"); r.rt = 80; p.read(&r); must(p.down(RT), "gachette retenue"); r.rt = 50; p.read(&r); must(!p.down(RT), "gachette lachee");
    r = {}; r.ry = 32767; p.read(&r); must(p.y < -.99f && p.x == 0 && p.moved, "stick en haut"); r.ry = 9000; p.read(&r); must(p.y == 0, "zone morte");
    r = {}; r.rx = r.ry = -32768; p.read(&r); must(std::fabs(std::sqrt(p.x * p.x + p.y * p.y) - 1) < .01f, "diagonale");
    must(code("croix") == A && code("L1") == LB && code("DpadUp") == Up && !code("Tab"), "noms");
    touches::Keys k; k.load("Z:\\absent.ini", GetKeyboardLayout(0));
    must(k.pad[touches::valider] == std::vector<int>{A} && k.pad[touches::preset2].empty() && k.pad[touches::tenir] == std::vector<int>{LB}, "boutons d'origine");
    must(k.now(touches::valider) != k.pad[touches::valider], "clavier d'abord"); k.on_pad = true; must(k.now(touches::valider) == k.pad[touches::valider], "puis manette");
    k.set_pad(touches::valider, "Zorglub"); must(k.pad[touches::valider] == std::vector<int>{A}, "nom inconnu : bouton d'origine");
    k.set_pad(touches::valider, "Aucune"); must(k.pad[touches::valider].empty(), "aucune");
}
void checkTranslations() {
    roue::Table table;
    for (const char* locale : {"en","fr","de","it","es","es-mx","pt-br","pl","ru","ja","ko","zh-cn","zh-tw"}) {
        const auto path = std::string("../mods/QuickMountWheel/Languages/QuickMountWheel.") + locale + ".txt";
        auto f = fopen(path.c_str(), "r");
        assert(f);
        const int count = table.speak(f);
        fclose(f);
        assert(count >= 158); // un texte pas encore traduit s'affiche en anglais
        for (const char* key : {"Damage", "Accuracy", "Handling", "Range", "Preset empty", "Last part used"})
            assert(table.words.count(key) && !table.say(key).empty());
        assert(table.say("missing key") == "missing key");
    }
}
void test_icons() {
    using namespace slot_icons;
    for(auto shape_id:{reflex,holo,scope}){
        const auto lens=glass(shape_id);
        const float top=shape_id==scope?33.f:30.f;
        const float bottom=shape_id==scope?83.f:shape_id==holo?68.f:63.f;
        OK(lens.center-lens.diameter/2>top && lens.center+lens.diameter/2<bottom);
    }
    roue::Spot s{};
    OK(classify(s,0)==State::locked);
    s.on=s.kept=100;
    s.choices={100};
    OK(classify(s,100)==State::locked);
    s.choices.push_back(0);
    OK(classify(s,100)==State::fitted);
    OK(classify(s,0)==State::available);
    OK(classify(s,100,true)==State::available);
    OK(classify(s,200)==State::locked);
    s.choices.push_back(200);
    OK(classify(s,200)==State::available);
    s.kept=200;
    OK(classify(s,200)==State::fitted);
    OK(classify(s,100)==State::available);
    s.on=s.kept=0;
    s.choices={100,0};
    OK(classify(s,0)==State::available && classify(s,100)==State::available);
    const auto clash=regles::kAll[0];
    roue::Wheel wheel{};
    wheel.weapon=clash.gun;
    montage::Record base{};
    base.b[0x28]=1;
    memcpy(base.b+0x10,&clash.base,4);
    wheel.parts_={base};
    wheel.workshop=false;
    OK(!wheel.can_carry(clash.part));
    wheel.workshop=true;
    OK(!wheel.can_carry(clash.part));
    uint32_t alternative=1;
    memcpy(base.b+0x10,&alternative,4);
    base.b[0x28]=0;
    wheel.bought_={base};
    OK(wheel.can_carry(clash.part));
    wheel.workshop=false;
    OK(!wheel.can_carry(clash.part));
    OK(shape(0,"Flexor 3× Fixed Zoom")==scope && shape(0,"Convert Holo")==holo);
    OK(shape(2,"Aftermath Suppressor")==can && shape(3,"Deever Tech Handstop")==handstop);
    OK(shape(5,"20-Round Metal")==straight && shape(5,"30-Round Metal")==curved);
    static int created=0,loaded=0,released=0;
    icones::g_folder=L"../mods/QuickMountWheel";
    icones::g_create=[](const char*){return created++;};
    icones::g_draw=[](int,float,float,float,float,float){OK(false);};
    icones::g_preload=[](const int*,int n){loaded+=n;};
    icones::g_release=[](int){++released;};
    enabled=false;
    for(int k=0;k<6;++k){
        OK(resolve(k,State::available,"",false).picture==slot_icons::native[k]);
        OK(!resolve(k,State::available,"",true).picture);
    }
    OK(resolve(0,State::fitted,"Flexor 3× Fixed Zoom",false).picture==0xC0B7035347B596C0);
    OK(created==0 && loaded==0);
    enabled=true;
    for(unsigned i=0;i<slot_icons::count;++i)for(unsigned j=0;j<3;++j) {
        int id=image(Shape(i),State(j));
        OK(id>=0 && image(Shape(i),State(j))==id);
    }
    OK(created==84 && loaded==84);
    OK(!resolve(0,State::fitted,"",false).picture);
    drop(); drop();
    OK(released==84 && image(reflex,State::fitted)==0 && created==84 && loaded==85);
    drop();
    OK(released==85);
    int ticks=1;
    while(!warm(3) && ticks<100)++ticks;
    OK(ticks==14 && created==84 && loaded==127); // away from the trunk, only the 42 images of the first page
    OK(warm(3) && loaded==127);
    ticks=1;
    while(!warm(3,true) && ticks<100)++ticks;
    OK(ticks==14 && loaded==169);
    drop();
    OK(released==169);
    enabled=false;
    OK(image(reflex,State::fitted)<0 && image(barrel,State::fitted)>=0); // the second page has no picture of the game to fall back on
    enabled=true; drop();
    OK(shape(7,"Lightweight")==stocklight && shape(7,"Heavy")==stock && shape(9,"Tactical Long")==railguard && shape(17,"")==engraving);
    roue::Table table;
    FILE* data=fopen("../mods/QuickMountWheel/Data/QuickMountWheel.txt","rb");
    OK(data);
    if(data){
        OK(table.load(data)); fclose(data);
        size_t duplicates=0;
        for(const auto& [gun,places]:table.places){
            wheel.weapon=gun;
            wheel.spots.clear();
            bool seen[roue::kKinds]={};
            for(const auto& place:places){
                if(place.kind>=roue::kKinds)continue;
                if(seen[place.kind])++duplicates;
                seen[place.kind]=true;
                roue::Spot slot{};
                slot.kind=place.kind; slot.slot=place.slot; slot.choices=place.order;
                wheel.spots.push_back(slot);
            }
            Selection selected;
            for(int i=0;i<int(wheel.spots.size());++i){
                wheel.hover=i; selected.update(wheel);
                for(int k=0;k<roue::kKinds;++k){
                    const int j=selected.index[k];
                    if(j>=0)OK(wheel.spots[j].kind==k && !wheel.spots[j].nothing());
                }
                const auto& spot=wheel.spots[i];
                if(!spot.nothing())OK(selected.index[spot.kind]==i);
            }
        }
        printf("Table: %zu weapons, %zu shared slots\n",table.places.size(),duplicates);
    }
    icones::g_create=nullptr; icones::g_preload=nullptr; icones::g_draw=nullptr;
    icones::g_release=nullptr; icones::g_folder.clear();
    printf("Icons: %d textures, %d loads, %d releases, %d errors\n",created,loaded,released,bad);
}
#include "hote.hpp"
#include <cstring>
#include "montage.hpp"

static void test_game_base() {
    // Read-only checks against a local data buffer, without a running game or either loader.
    static unsigned char* image;
    static size_t calls;
    static std::string message;
    size_t size = 0;
    for (const auto& c : montage::kCode)
        if (size < c.at + sizeof c.bytes) size = c.at + sizeof c.bytes;
    image = static_cast<unsigned char*>(VirtualAlloc(nullptr,size,MEM_RESERVE | MEM_COMMIT,PAGE_READWRITE));
    assert(image);
    for (const auto& c : montage::kCode) memcpy(image+c.at,c.bytes,sizeof c.bytes);
    const auto legacy = +[](uint64_t id,const uint64_t*,int,uint64_t* out){
        assert(id == montage::kGameBase);
        ++calls; out[0] = reinterpret_cast<uint64_t>(image); return true;
    };
    const auto log = +[](const char* s){ message = s; };
    const auto bind = [](auto& fn,const char* key){
        assert(strcmp(key,"getGameBase")==0);
        fn = +[]()->void* {return image;}; return true;
    };
    montage::GameImage host{};
    assert(!montage::start(legacy,log,host));
    assert(!calls && !montage::g_base && message.find("missing")!=std::string::npos);
    host.getBase = +[]()->void* {return nullptr;};
    assert(!montage::start(legacy,log,host));
    assert(!calls && !montage::g_base && message.find("null")!=std::string::npos);
    host.bind(bind,false);
    assert(montage::start(legacy,log,host) && !calls);
    host.bind(bind,true);
    assert(montage::start(legacy,log,host) && !calls);
    host.getBase = nullptr;
    assert(montage::start(legacy,log,host) && calls==1);
    host.getBase = +[]()->void* {return nullptr;};
    assert(montage::start(legacy,log,host) && calls==2);
    host.bind(bind,false);
    for (const auto& c : montage::kCode) {
        image[c.at] ^= 1;
        assert(!montage::start(legacy,log,host));
        assert(!montage::g_base && message.find("unexpected")!=std::string::npos);
        image[c.at] ^= 1;
    }
    assert(calls==2);
    assert(VirtualFree(image,0,MEM_RELEASE));
    image=nullptr;
    montage::g_call=nullptr;
    montage::g_log=nullptr;
}

static void test_host() {
    using namespace hote;
    const auto local = GetModuleHandleW(nullptr);
    const auto other = GetModuleHandleW(L"kernel32.dll");
    assert(local && other && local != other);
    const auto mock = [&](const wchar_t* key) -> HMODULE {
        if (!wcscmp(key, L"ViceHook.dll")) return other;
        return !wcscmp(key, LR"(D:\Test\ViceHook.dll)") ||
               !wcscmp(key, LR"(D:\Test\mods\ViceHook.dll)") ? local : nullptr;
    };
    assert(choose(LR"(D:\Test\Plugins\mod.asi)",mock)==local);
    assert(choose(LR"(D:\Test\mods\mod.asi)",mock)==local);
    assert(choose(LR"(D:\Custom\mod.asi)",mock)==other);
    assert(identify([](const char*){return false;}) == Provider::missing);
    assert(identify([](const char* k){return strcmp(k,"nativeCall") != 0;}) == Provider::missing);
    assert(identify([](const char* k){return strcmp(k,"vise_compat_vicehook_init") != 0;}) == Provider::standalone);
    assert(identify([](const char*){return true;}) == Provider::bridge);
    float (*width)(const char*,float,int) = nullptr;
    assert(!bindWidth([](auto&,const char*){return false;},width));
    assert(bindWidth([](auto&,const char* k){return !strcmp(k,"getTextWidth");},width));
    basicWidth=[](const char*,float size){return size;};
    assert(width("test",1,0)==.74f);
    assert(bindWidth([](auto&,const char* k){return !strcmp(k,"getTextWidthFont");},width));
}
// Second page: every gun of the table, as if the player owned everything.
void test_workshop() {
    roue::Table table;
    FILE* data=fopen("../mods/QuickMountWheel/Data/QuickMountWheel.txt","rb");
    assert(data && table.load(data)); fclose(data);
    const auto build=[&](uint32_t gun){
        roue::Wheel w{}; w.table=&table; w.weapon=gun; w.workshop=w.all_parts=true;
        for(const auto& place:table.places.at(gun)){
            roue::Spot s; s.kind=place.kind; s.slot=place.slot; s.choices=place.order;
            const bool grip=std::any_of(std::begin(regles::kPairs),std::end(regles::kPairs),[&](const regles::Pair& r){return r.gun==gun && r.slot==s.slot && !r.other;});
            if(roue::kCanBare[s.kind] || (s.page() && grip))s.choices.push_back(0);
            if(s.page())s.on=s.kept=s.choices.empty()?0:s.choices[0];
            w.spots.push_back(s);
        }
        std::stable_sort(w.spots.begin(),w.spots.end(),[](const auto& a,const auto& b){return a.kind<b.kind;});
        w.seat_second();
        return w;
    };
    const auto clash_in=[](const roue::Wheel& w){
        for(size_t a=0;a<w.spots.size();++a)for(size_t b=a+1;b<w.spots.size();++b)
            if(w.conflict(w.spots[a].slot,w.spots[a].kept,w.spots[b].slot,w.spots[b].kept))return true;
        return false;
    };
    for(const auto& s:regles::kShort){ // every one of them is a stock of the table
        bool found=false;
        for(const auto& [gun,places]:table.places)for(const auto& p:places)if(!strcmp(roue::kKindName[p.kind],"Stock"))found|=std::count(p.order.begin(),p.order.end(),s.part)>0;
        OK(found);
    }
    OK(regles::stock_of(0x0ACBC3F4)==regles::Stock::fixed && regles::stock_of(0x456F700D)==regles::Stock::collapsible && regles::stock_of(0)==regles::Stock::fixed);
    int guns=0,slots=0,tried=0,pulled=0;
    std::map<uint32_t,int> used;
    for(const auto& [gun,places]:table.places){
        roue::Wheel w=build(gun);
        const auto second=std::count_if(places.begin(),places.end(),[](const auto& p){return p.kind>=roue::kKinds;});
        int cells=0;
        for(const auto& s:w.spots)if(s.page()){OK(s.home>=0 && !(cells>>s.home&1)); cells|=1<<s.home; ++slots;}
        OK(std::count_if(w.spots.begin(),w.spots.end(),[](const auto& s){return s.page();})==second && second<=roue::kKinds);
        guns+=second>0;
        // the factory gun may break a rule (a grip its stock hides): settle it first
        for(int i=0;i<(int)w.spots.size();++i){std::vector<roue::Wheel::Change> more; uint32_t blame; if(w.spots[i].page())OK(w.choose(i,w.spots[i].kept,more,blame));}
        OK(!clash_in(w));
        for(int i=0;i<(int)w.spots.size();++i)for(const uint32_t part:w.spots[i].choices){
            std::vector<roue::Wheel::Change> more; uint32_t blame=0;
            roue::Wheel x=w;
            const bool good=x.choose(i,part,more,blame);
            if(!good)printf("  %s %s: no solution, %08X\n",table.name(gun).c_str(),table.name(part).c_str(),blame);
            OK(good && !clash_in(x) && x.spots[i].kept==part);
            ++tried; pulled+=!more.empty();
            OK(x.choose(i,w.spots[i].kept,more,blame)); // back to where it was: what came along goes back too
            for(size_t k=0;k<w.spots.size();++k)OK(x.spots[k].kept==w.spots[k].kept);
        }
        for(const auto& r:regles::kPairs)if(r.gun==gun){
            OK(table.names.count(r.part) && (!r.other || table.names.count(r.other)));
            const auto in=[&](uint32_t part){return std::any_of(places.begin(),places.end(),[&](const auto& p){return std::find(p.order.begin(),p.order.end(),part)!=p.order.end();});};
            OK(in(r.part) && (!r.other || in(r.other)) && std::any_of(places.begin(),places.end(),[&](const auto& p){return p.slot==r.slot;}));
        }
    }
    for(const auto& r:regles::kPairs)OK(table.places.count(r.gun));
    // Duke 556: the 7" barrel brings the pistol handguard, and the foregrip it cannot carry is not lost when the barrel goes back
    roue::Wheel d=build(0x298D4E30);
    const auto at=[&](int kind){for(int i=0;i<(int)d.spots.size();++i)if(d.spots[i].kind==kind)return i;return -1;};
    std::vector<roue::Wheel::Change> more; uint32_t blame=0;
    OK(d.choose(at(6),0x0D9EE64F,more,blame) && more.size()==1 && d.spots[at(9)].kept==0x390B62C5);
    OK(d.choose(at(6),d.spots[at(6)].on,more,blame) && d.spots[at(9)].kept==d.spots[at(9)].on);
    std::erase(d.spots[at(9)].choices,0x390B62C5u); // not owned: refused, and nothing moves
    OK(!d.choose(at(6),0x0D9EE64F,more,blame) && blame==d.spots[at(9)].on && d.spots[at(6)].kept==d.spots[at(6)].on);
    // a preset stored in the field keeps the workshop parts, and only the trunk may change them
    {
        roue::Wheel f=build(0x298D4E30);
        std::erase_if(f.spots,[](const auto& s){return s.page();}); f.workshop=false;
        montage::Record barrel{}; const uint32_t slot=0xD63DF56E,standard=0x276D19EB;
        barrel.b[0x28]=1; memcpy(barrel.b+0x10,&standard,4);
        f.parts_={barrel};
        const auto far_=f.far_slots(); OK(far_.size()>=5);
        memoire::Memory m; m.preset[0][f.weapon]={{slot,0x0D9EE64F}}; m.preset[1][f.weapon]={};
        for(const auto& s:f.spots)m.preset[0][f.weapon][s.slot]=s.kept,m.preset[1][f.weapon][s.slot]=s.kept;
        OK(!memoire::active(m,f,0) && memoire::active(m,f,1)); // the second one is from before 1.2.0
        const auto lacking=prereglages::Panel::lacking(m,f,0);
        OK(lacking.size()==1 && lacking[0].why==roue::Wheel::trunk && lacking[0].kind==6);
        OK(prereglages::reason(table,lacking[0])=="Only at the trunk" && memoire::recall(m,f,0)==1);
        roue::Wheel t=build(0x298D4E30);
        OK(memoire::recall(m,t,0)==0); // at the trunk: fitted, and the handguard follows
        for(const auto& s:t.spots){if(s.kind==6)OK(s.kept==0x0D9EE64F); if(s.kind==9)OK(s.kept==0x390B62C5);}
        OK(!clash_in(t));
    }
    // the first page alone: nothing of the second one is ever touched
    roue::Wheel off=build(0x298D4E30); off.all_parts=false;
    OK(off.resolve(0,0,more,blame) && more.empty());
    OK(!off.usable(0x9A605B86,false) && off.usable(0x9A605B86,true) && off.usable(0x298D4E30,false));
    LARGE_INTEGER a,b,hz; QueryPerformanceFrequency(&hz); QueryPerformanceCounter(&a);
    roue::Wheel big=build(0x298D4E30); for(int i=0;i<1000;++i)big.resolve(at(6),0x0D9EE64F,more,blame);
    QueryPerformanceCounter(&b);
    printf("Second page: %d guns, %d slots, %d choices, %d bring another part, %.1f us for one check, %d errors\n",guns,slots,tried,pulled,(b.QuadPart-a.QuadPart)*1000./hz.QuadPart,bad);
}
int main() {
    test_host();
    test_game_base();


    test_icons();
    test_workshop();
    checkTranslations();
    {
        float buf[12]{};
        const uint64_t ptr=(uint64_t)buf;
        const effets::Meter m{effets::kKinds[1].label,0,6,10,.6f,ptr};
        w(ptr+8,m.label);
        buf[4]=buf[7]=buf[8]=6; buf[6]=10; buf[10]=.6f;
        jauges::Line line;
        static int changes=0;
        auto signal=[](uint64_t){++changes;};
        auto run=[&](float x,float y){line.set(m,x,y,signal,signal);};
        run(6,5); run(6,5);
        OK(buf[7]==6 && buf[8]==5 && changes==2);
        run(5,5); OK(buf[7]==5 && buf[8]==5 && changes==4);
        run(5,7); run(6,6);
        OK(buf[7]==6 && buf[8]==6 && buf[10]==.6f && buf[4]==6);
        run(6,5); buf[8]=8; run(6,6); OK(buf[8]==8);
        buf[8]=6; run(6,11); OK(buf[8]==6);
    }
    languages(); pads(); mouseOptions(); mouseTravel(); mouseLikeGame(); cursorScale(); slotNavigation();
    const uint64_t g = (uint64_t)VirtualAlloc(nullptr, 0xAC00000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    const uint64_t h = (uint64_t)VirtualAlloc(nullptr, 0x100000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    OK(!page::start(g));
    const uint8_t a[] = {0x56, 0x48, 0x83, 0xEC, 0x30, 0x85, 0xC9, 0x0F, 0x84, 0x8D, 0, 0, 0, 0x89, 0xCE}, b[] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x28},
                  c[] = {0x48, 0x8B, 0x01, 0xFF, 0x49, 0x10, 0x75, 0x2A, 0x49, 0xB8, 0, 0};
    memcpy((void*)(g + 0x1540FD0), a, 15); memcpy((void*)(g + 0x4B40), b, 12); memcpy((void*)(g + 0x4D9DAB0), c, 12);
    OK(page::start(g));
    const uint64_t root = h + 0x1000, cls = h + 0x200, ccls = h + 0x240, list = h + 0x2000, items = h + 0x2100, bind = h + 0x3000, groups = h + 0x8000;
    w<uint8_t>(g + 0x4B40, 0xC3); w<uint8_t>(g + 0x4D9DAB0, 0xC3); // prendre et rendre le verrou : rien
    w<uint16_t>(g + 0x1540FD0, 0xB848); w(g + 0x1540FD2, root); w<uint8_t>(g + 0x1540FDA, 0xC3);
    w<uint32_t>(cls + 0x18, page::kRootClass); w<uint32_t>(ccls + 0x18, page::kCardClass);
    w<uint32_t>(g + 0x9E24948, 4); w(g + 0x9E24950, groups);
    uint32_t m = page::kRoot; m = (m ^ (m >> 16)) * 0x85EBCA6Bu; m = (m ^ (m >> 13)) * 0xC2B2AE35u; m ^= m >> 16;
    for (int i = 0; i < 4; ++i) memset((void*)(groups + i * 0x190), 0x80, 16);
    const uint64_t gr = groups + ((m >> 7) & 3) * 0x190;
    w<uint8_t>(gr + 5, m & 0x7F); w<uint32_t>(gr + 0x10 + 5 * 0x18, page::kRoot); w(gr + 0x18 + 5 * 0x18, bind);
    w<uint32_t>(bind + 0x4C0, 0xB00035B2); w<uint32_t>(bind + 0x4C8, page::kRootClass);
    w(root, cls); w(root + page::kCards, list); w(list + 8, items); w<uint32_t>(items + 8, 8); w<uint32_t>(items + 12, 8); w<uint32_t>(items + 16, 8);
    for (int i = 0; i < 8; ++i) {
        const uint64_t e = h + 0x4000 + i * 0x20, k = h + 0x5000 + i * 0x100;
        w(items + 0x28 + 8 * i, e); w(e + 8, k); w(k, ccls); w<int>(k + 0x0C, i); w<uint8_t>(k + 0x18, 1);
    }
    page::View v;
    OK(v.find() && v.root == root && v.card[7] == h + 0x5700 && !v.modify());
    w<uint8_t>(root + page::kModify, 1); OK(!v.modify()); w<uint8_t>(root + page::kTabWeapon, 1); OK(v.modify());
    w<int>(h + 0x5300 + 0x0C, 9); OK(!v.find()); w<int>(h + 0x5300 + 0x0C, 3); OK(v.find());
    { // Meme objet de la roue. Seul le sous-ecran natif peut ouvrir l'atelier.
        OK(!page::workshop(page::screen_id(), true)); // controleur absent
        const uint64_t ctl = h + 0x9000, meta = h + 0x9200, ref = h + 0x9400;
        uint32_t key = page::kControl;
        key = (key ^ (key >> 16)) * 0x85EBCA6Bu; key = (key ^ (key >> 13)) * 0xC2B2AE35u; key ^= key >> 16;
        const uint64_t group = groups + ((key >> 7) & 3) * 0x190;
        w<uint8_t>(group + 2, key & 0x7F); w(group + 0x40, page::kControl); w(group + 0x48, ref);
        w<uint32_t>(ref + 0x4C0, 0xB00035B2); w(ref + 0x4C8, page::kControlClass);
        w(ctl, meta); w(meta + 0x18, page::kControlClass); w(g + 0x1540FD2, ctl);
        for (int id : {4, 5, 4, 0, 6, 5}) {
            w(ctl + 0x1C, id);
            OK(page::screen_id() == id);
            OK(page::workshop(page::screen_id(), true) == (id == 5));
            OK(!page::workshop(page::screen_id(), false));
            OK(page::kept_shut(page::screen_id(), true) == (id != 5));
            OK(!page::kept_shut(page::screen_id(), false));
            OK(page::hold_to_open(page::screen_id()) == (id == 5 ? 800u : 1000u));
        }
        w(meta + 0x18, page::kRootClass); OK(!page::workshop(page::screen_id(), true));
        w(g + 0x1540FD2, root); OK(v.find() && v.modify());
    }
    page::Card before, want;
    OK(page::copy(v.card[2], before.b, sizeof before)); want = before;
    const uint64_t pic = 0x29F45D1CA0261D0D; memcpy(want.b + 0x10, &pic, 8); want.b[0x58] = 9; want.b[page::kMultiple] = 1;
    const auto tell = [](uint64_t) { ++told; };
    OK(page::put(v.card[2], want, tell) == 2 && told == 1 && page::peek<uint64_t>(v.card[2] + 0x10) == pic && !page::peek<uint8_t>(v.card[2] + 0x58)); // 58 : une reference, jamais ecrite
    OK(!page::put(v.card[2], want, tell)); OK(page::put(v.card[2], before, tell) == 2);
    page::Card after; page::copy(v.card[2], after.b, sizeof after); OK(!memcmp(after.b, before.b, sizeof after));
    // images : trois objets tries
    const uint64_t table = h + 0x20000, rows = h + 0x22000, tab = h + 0x21000;
    w(g + 0xABB75A0, table); w(table + 0x110, tab); w<uint16_t>(table + 0x118, 3);
    const uint32_t keys[3] = {0x100, 0x200, 0xF0000000};
    for (int i = 0; i < 3; ++i) {
        w(tab + i * 0x30, keys[i]); w(tab + i * 0x30 + 0x20, rows + i * 0x100); w<uint16_t>(tab + i * 0x30 + 0x28, 2);
        for (int r = 0; r < 2; ++r) w<uint32_t>(rows + i * 0x100 + r * 24, 0xAA + r), w<uint64_t>(rows + i * 0x100 + r * 24 + 8, 0x1000 * (i + 1) + r);
    }
    for (int i = 0; i < 3; ++i) w<uint64_t>(rows + i * 0x100 + 24, 0x5000 + i);
    OK(page::shows(0x200, 0x5001) && !page::shows(0x100, 0x5001) && !page::shows(0x150, 0x5001) && !page::shows(0x200, 0) && page::shows(0xF0000000, 0x5002) && !page::shows(0xFFFFFFFF, 0x5002));
    { // arme 3D : place devant la camera et changements un par un
        arme3d::Setup s; s.turn = 0; s.up = 0; s.size = .5f; s.far_most = 9;
        const auto near_ = [](float a, float b) { return std::fabs(a - b) < .001f; };
        auto p = arme3d::place({10, 20, 5}, {0, 0, 0}, 90, 1, s); OK(near_(p.at.x, 10) && near_(p.at.y, 21) && near_(p.at.z, 5));
        p = arme3d::place({10, 20, 5}, {0, 0, 1.5707963f}, 90, 1, s); OK(near_(p.at.x, 9) && near_(p.at.y, 20));
        p = arme3d::place({0, 0, 0}, {1.5707963f, 0, 0}, 1.5707963f, 1, s); OK(near_(p.at.z, 1) && near_(p.at.y, 0));
        s.up = .25f; p = arme3d::place({0, 0, 0}, {0, 0, 0}, 90, 1, s); OK(near_(p.at.z, .5f) && near_(p.at.y, 1));
        for (int zone = 1; zone <= 4; ++zone) for (float ratio : {16 / 9.f, 21 / 9.f, 1.6f}) for (float pitch : {-.6f, 0.f, .5f}) // toute arme remplit sa zone sans en sortir
            for (auto box : {std::pair<arme3d::Vec, arme3d::Vec>{{-.32f, -.04f, -.12f}, {.7f, .04f, .13f}}, {{-.05f, -.02f, -.1f}, {.18f, .02f, .06f}}, {{-.5f, -.05f, -.2f}, {1.1f, .05f, .15f}}, {{-.1f, -.03f, -.4f}, {.3f, .03f, .1f}}}) {
                s.zone = zone; s.ratio = ratio; const auto z = arme3d::zone_of(s); float e[4];
                arme3d::fit({10, 20, 5}, {pitch, 0, 1.2f}, 50.75f, box.first, box.second, z, s.fill, s.turn, e);
                const float full = std::max((e[1] - e[0]) / z.w, (e[3] - e[2]) / z.h);
                OK(e[0] > z.x - z.w / 2 && e[1] < z.x + z.w / 2 && e[2] > z.y - z.h / 2 && e[3] < z.y + z.h / 2 && z.x - z.w / 2 >= -ratio / 2 - .001f && z.x + z.w / 2 <= ratio / 2);
                OK(full > .75f);
            }
        { // la boite suit les pieces, et l'arme touche bien les deux bouts ou le haut et le bas
            const arme3d::Box m4{{-.32f, -.04f, -.12f}, {.52f, .04f, .13f}}, none{};
            OK(near_(arme3d::box_of(m4, none, false, false).high.x, .52f) && arme3d::box_of(m4, none, true, false).high.x > .68f && arme3d::box_of(m4, none, false, true).high.z > .16f);
            OK(near_(arme3d::box_of(m4, {{-.32f, -.04f, -.2f}, {.75f, .04f, .15f}}, true, true).high.x, .75f) && near_(arme3d::box_of(m4, {{-9, -9, -9}, {9, 9, 9}}, false, false).high.x, .52f));
            arme3d::Setup t; const auto z = arme3d::zone_of(t); float e[4];
            const auto place_of = [&](const char* name, arme3d::Vec lo, arme3d::Vec hi) {
                arme3d::fit({0, 0, 0}, {-.1f, 0, 1}, 50.75f, lo, hi, z, t.fill, t.turn, e);
                printf("%s : %.0f a %.0f, %.0f a %.0f px\n", name, 1280 + e[0] * 1440, 1280 + e[1] * 1440, 720 - e[3] * 1440, 720 - e[2] * 1440);
                OK(720 - e[3] * 1440 > 580 && 720 - e[2] * 1440 < 1437 && 1280 + e[1] * 1440 < 1447 && (e[1] - e[0] > z.w * .95f || e[3] - e[2] > z.h * .95f));
            };
            place_of("M4 40 coups", {-.321f, -.057f, -.195f}, {.589f, .038f, .156f}); place_of("Remington", {-.513f, -.046f, -.131f}, {.713f, .03f, .092f});
            place_of("Beretta", {-.08f, -.02f, -.14f}, {.27f, .02f, .11f}); place_of("pistolet nu", {-.06f, -.02f, -.06f}, {.14f, .02f, .08f}); place_of("PM", {-.2f, -.03f, -.2f}, {.33f, .03f, .1f});
            for (const bool quiet : {false, true}) {
                const auto b = arme3d::box_of(m4, none, quiet, true);
                arme3d::fit({0, 0, 0}, {-.1f, 0, 1}, 50.75f, b.low, b.high, z, t.fill, t.turn, e);
                printf("zone 4 : %.0f x %.0f px, arme %.0f a %.0f, %.0f a %.0f px\n", z.w * 1440, z.h * 1440, 1280 + e[0] * 1440, 1280 + e[1] * 1440, 720 - e[3] * 1440, 720 - e[2] * 1440);
                OK(std::max((e[1] - e[0]) / z.w, (e[3] - e[2]) / z.h) > .95f);
            }
        }
        { // le flou de la roue : meme fiche que dans data.rpf, posee dans une fausse memoire
            static uint8_t pile[336], flou[176], items[96]; static uint32_t keys[8] = {}; std::vector<uint8_t> zone(0x40);
            const uint64_t base = (uint64_t)zone.data() - 0xAB76110;
            const auto put = [](uint8_t* p, int at, uint32_t v) { memcpy(p + at, &v, 4); };
            put(pile, 0, 0x9BE663D3); put(pile, 0x9C, 1); uint8_t* f = flou; memcpy(pile + 0xA0, &f, 8);
            put(flou, 0, 1); put(flou, 4, 2); put(flou, 8, 0x3F800000); put(flou, 0x10, 3); put(flou, 0x40, 0x40A00000); put(flou, 0x44, 0x41200000); put(flou, 0x94, 0x41C80000); put(flou, 0xAC, 0x100);
            uint8_t* p = pile; memcpy(items + 48, &p, 8);
            keys[(0x9BE663D3 & 3) * 2] = 7; const int k = ((0x9BE663D3 & 3) + 1) & 3; keys[k * 2] = 0x9BE663D3; keys[k * 2 + 1] = 1; // une collision
            uint8_t *kk = (uint8_t*)keys, *ii = items; put(zone.data(), 0x18, 4); memcpy(zone.data() + 0x20, &kk, 8); memcpy(zone.data() + 8, &ii, 8);
            std::vector<uint8_t> before(flou, flou + 176);
            arme3d::WheelBlur b;
            for (int how = 1; how <= 6; ++how) {
                OK(!strcmp(b.spare(true, base, how), "arme epargnee")); OK(flou[0xA4] == (how & 1 ? 4 : 0) && flou[0x14] == (how & 2 ? 1 : 0) && flou[0xAC] == (how & 4 ? 1 : 0) && flou[0xAD] == 1);
                b.spare(false, base, 0); OK(!memcmp(flou, before.data(), 176));
            }
            OK(!strcmp(b.spare(true, base, 7), "pile de l'armurier inconnue")); OK(!memcmp(flou, before.data(), 176)); // rien d'ecrit sans la fiche de l'armurier
            put(flou, 0x10, 5); OK(!strcmp(b.spare(true, base, 1), "flou inconnu")); put(flou, 0x10, 3);
            static uint8_t pile2[336], flou2[176]; put(pile2, 0, 0x6F9D18D6); put(pile2, 0x9C, 1); f = flou2; memcpy(pile2 + 0xA0, &f, 8); p = pile2; memcpy(items, &p, 8);
            put(flou2, 0, 1); put(flou2, 4, 1); put(flou2, 0x14, 1); put(flou2, 0xA4, 4); put(flou2, 0xAC, 1); put(flou2, 0x40, 0x3F800000);
            for (int i = 0; i < 4; ++i) if (!keys[i * 2]) { keys[i * 2] = 0x6F9D18D6; keys[i * 2 + 1] = 0; }
            if (arme3d::WheelBlur::find(base, 0x6F9D18D6) == pile2) for (int how = 7; how <= 9; ++how) {
                b.spare(true, base, how); OK(flou[4] == 1 && flou[0xAC] == 1 && (*(uint32_t*)(flou + 0x40) == 0x40A00000) == (how == 8) && (*(uint32_t*)(flou + 0x94) == 0x41C80000) == (how == 9));
                b.spare(false, base, 0); OK(!memcmp(flou, before.data(), 176));
            } else OK(false);
            OK(!strcmp(b.spare(true, 0x1000, 4), "lecture refusee"));
        }
        OK(near_(arme3d::daylight(2), 0) && near_(arme3d::daylight(13), 1) && near_(arme3d::daylight(23.9f), 0) && near_(arme3d::daylight(6.5f), .5f));
        OK(near_(arme3d::lamp_power(1, .25f), 3) && std::fabs(arme3d::lamp_power(12, .25f) - 300) < 1);
        arme3d::Parts shown{{1, 5}, {2, 0}}, want{{1, 6}, {2, 7}}; uint32_t slot, off, on;
        OK(arme3d::next(shown, want, slot, off, on) && slot == 1 && off == 5 && on == 6); shown[1] = 6;
        OK(arme3d::next(shown, want, slot, off, on) && slot == 2 && off == 0 && on == 7); shown[2] = 7;
        OK(!arme3d::next(shown, want, slot, off, on));
    }
    { // notes : les trois panneaux releves a l'essai 7, avec les effets du journal
        montage::g_base = g;
        const uint64_t items = h + 0x30000, list = h + 0x38000, ids = h + 0x3C000;
        struct Row { uint32_t item; int d, p, m, r; };
        const Row all[] = {{0x0C05C5C7, 0, 0, 1, 0}, {0x0D4E3DF8, 0, -7, 7, 0}, {0x298D4E30, 50, 60, 58, 62}, {0x4FE8C0F5, 0, 0, 0, 0}, {0x77D431B1, 0, 0, -4, 0}, {0x799A1CB0, 0, 4, -4, 0},
                           {0x82A128DB, 0, 3, -3, 0}, {0x8D265C55, 0, 0, -5, 0}, {0x8D379DBB, 0, 5, -5, 0}, {0x9308FFA4, 0, 5, -5, 0}, {0xCEFBB8B9, 0, 8, -8, 8}, {0xD102823E, 0, 3, 0, 0},
                           {0xD5149C20, 0, 0, -4, 0}, {0xD56C1F76, 0, 0, 1, 0}, {0xDCC9B6E9, 0, 4, -4, -5}, {0xEDA1A655, 0, 0, 4, -4}, {0xF70AEB6B, 0, 2, -3, -3}};
        const int n = (int)std::size(all);
        w(table + 0x58, items); w<uint16_t>(table + 0x60, (uint16_t)n); w(table + 0x30, list); w<uint16_t>(table + 0x38, (uint16_t)(n * 4));
        for (int i = 0; i < n; ++i) {
            w(items + i * 0x68, all[i].item); w(items + i * 0x68 + 0x58, ids + i * 16); w<uint16_t>(items + i * 0x68 + 0x60, 4);
            const int v[4] = {all[i].d, all[i].p, all[i].m, all[i].r};
            for (int k = 0; k < 4; ++k) { const uint32_t id = 1000 + i * 4 + k; w(ids + i * 16 + k * 4, id); w(list + (i * 4 + k) * 28, id); w(list + (i * 4 + k) * 28 + 4, effets::kKinds[k].effect); w(list + (i * 4 + k) * 28 + 12, (float)v[k]); }
        }
        const std::vector<uint32_t> common{0xEDA1A655, 0x0D4E3DF8, 0x0C05C5C7, 0xD56C1F76};
        const auto check = [&](std::vector<uint32_t> more, std::array<float, 4> want_) {
            more.insert(more.end(), common.begin(), common.end());
            const auto got = effets::total(0x298D4E30, more);
            for (int k = 0; k < 4; ++k) OK(std::fabs(got[k] - want_[k]) < .001f);
        };
        check({0xD102823E, 0x9308FFA4, 0x77D431B1, 0x4FE8C0F5, 0xF70AEB6B, 0x8D379DBB}, {5.f, 6.8f, 5.4f, 5.5f});
        check({0x799A1CB0, 0x8D265C55, 0xD5149C20}, {5.f, 5.7f, 5.8f, 5.8f});
        check({0xCEFBB8B9, 0xD102823E, 0xDCC9B6E9, 0x82A128DB, 0x4FE8C0F5}, {5.f, 7.1f, 5.6f, 6.1f});
        // places des champs de la jauge : une description inventee (nom puis place), puis sans la preuve
        const uint64_t meter = h + 0x40000, cls2 = h + 0x41000, fields = h + 0x42000;
        const struct { const char* n; uint32_t at; } f[7] = {{"StatLabel", 8}, {"StatMeterMax", 0x18}, {"MeterNubPosition", 0x28}, {"StatValueDifferenceColor", 0x2C}, {"StatMeterValue", 0x10}, {"StatMeterTargetValue", 0x1C}, {"StatValueDifference", 0x14}};
        w(meter, cls2); w(cls2 + 0x40, fields);
        for (int i = 0; i < 7; ++i) w(fields + i * 24, effets::name(f[i].n)), w(fields + i * 24 + 12, f[i].at);
        auto q = effets::places(meter); OK(q.ready && q.value == 0x10 && q.target == 0x1C && q.gap == 0x14);
        w<uint32_t>(fields + 24 + 12, 0x30); q = effets::places(meter); OK(!q.ready && q.names == 7);
        // pastilles MODIF : cinq images, une grisee
        const uint64_t hall = h + 0x60000, data = h + 0x61000, icons[5] = {page::kSight, page::kMuzzle, page::kMagazine, page::kAccessory, page::kGrip};
        w(hall + 0x168, data);
        for (int i = 0; i < 5; ++i) { const uint64_t c = h + 0x62000 + i * 0x30; w(data + 0x20 + i * 8, c); w<uint32_t>(c + 8, i == 3 ? 1 : 2); w(c + 0x10, icons[i]); }
        w(data + 0x60, h + 0x62000 - 0x30); // une autre case, juste avant : son image n'est pas la notre
        const std::vector<uint64_t> look(icons, icons + 5);
        auto found = effets::chips(hall, look); OK(found.size() == 5 && found[3].icon == page::kAccessory && page::peek<uint32_t>(found[3].at + effets::kState) == 1);
    }
    { // Public artwork and weapon table, no game data required
        for (int i = 2; i <= 13; ++i) {
            char path[80];
            snprintf(path, sizeof path, "../mods/QuickMountWheel/Icons/jeu-%02d.png", i);
            OK(GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES);
        }
        roue::Table table_;
        FILE* f = fopen("../mods/QuickMountWheel/Data/QuickMountWheel.txt", "r");
        OK(f && table_.load(f) && !table_.places.empty());
        if (f) fclose(f);
    }
    { // piece d'avant et prereglages
        memoire::Memory m; roue::Wheel w; w.weapon = 7; w.hover = 0;
        roue::Spot a; a.slot = 1; a.on = a.kept = 10; a.choices = {10, 11, 0}; roue::Spot b; b.slot = 2; b.kept = b.on = 20; b.choices = {20, 21};
        w.spots = {a, b};
        OK(!memoire::back(m, w) && !memoire::note(m, w) && memoire::recall(m, w, 0) == -1);
        memoire::store(m, w, 0);
        memoire::keep(w.spots[0], 11); memoire::keep(w.spots[1], 21); OK(memoire::note(m, w)); memoire::store(m, w, 2);
        for (auto& s : w.spots) s.on = s.kept; // monte
        OK(memoire::back(m, w) && w.spots[0].kept == 10 && w.spots[0].pick == 0 && w.spots[1].kept == 21);
        OK(memoire::back(m, w) && w.spots[0].kept == 11); // second appui : annule
        OK(memoire::recall(m, w, 0) == 0 && w.spots[0].kept == 10 && w.spots[1].kept == 20);
        w.spots[1].on = w.spots[1].kept = 20; w.spots[1].choices = {20};
        OK(memoire::recall(m, w, 2) == 1 && w.spots[0].kept == 11 && w.spots[1].kept == 20); // la piece non possedee est laissee
        m.path = L"memoire-test.txt"; OK(m.save() && m.save());
        memoire::Memory n; FILE* f = fopen("memoire-test.txt", "r"); OK(f); if (f) { n.load(f); fclose(f); } remove("memoire-test.txt");
        OK(n.before == m.before && n.preset[0] == m.preset[0] && n.preset[1].empty() && n.preset[2] == m.preset[2]);
    }
    { // la touche de la roue gardee tenue
        volatile SHORT real = GetAsyncKeyState(VK_F24); (void)real;
        OK(tenue::install(GetModuleHandleW(nullptr)) && !(GetAsyncKeyState(VK_F24) & 0x8000));
        tenue::hold(VK_F24); OK((GetAsyncKeyState(VK_F24) & 0x8000) && !(GetAsyncKeyState(VK_F23) & 0x8000) && tenue::on());
        Sleep(600); OK(!(GetAsyncKeyState(VK_F24) & 0x8000)); // plus de signe de vie : lachee
        tenue::hold(VK_F24); tenue::drop(); OK(!(GetAsyncKeyState(VK_F24) & 0x8000));
        RAWINPUT r{}; r.header.dwType = RIM_TYPEMOUSE; r.data.mouse.usButtonFlags = RI_MOUSE_WHEEL | RI_MOUSE_LEFT_BUTTON_DOWN; r.data.mouse.usButtonData = 120; r.data.mouse.lLastX = 5;
        tenue::quiet(r); OK(r.data.mouse.lLastX == 5); tenue::take_aim();
        tenue::quiet(r); OK(r.data.mouse.usButtonFlags == RI_MOUSE_LEFT_BUTTON_DOWN && !r.data.mouse.usButtonData && r.data.mouse.lLastX == 0); tenue::give_aim(); OK(!tenue::aim_ours()); // ni molette ni mouvement pour le jeu, le clic passe
        OK(tenue::install_raw()); { UINT z = 0; GetRawInputData(nullptr, RID_INPUT, nullptr, &z, sizeof(RAWINPUTHEADER)); } // l'appel d'user32 passe par nous, et rend la main
        OK(!tenue::wheel_ours()); tenue::take_wheel(); OK(tenue::wheel_ours()); tenue::give_wheel(); OK(!tenue::wheel_ours());
        tenue::Keeper k; OK(!k.step(false, true, true, false, 1000) && k.step(true, true, true, false, 1000) && k.step(true, true, false, false, 2000));
        OK(k.step(false, true, false, false, 3000) && !k.step(false, true, true, false, 3100)); // nom fini, puis la vraie touche
        OK(k.step(true, true, false, false, 4000) && !k.step(false, false, false, false, 4100)); // panneau ferme
        OK(k.step(true, true, false, false, 5000) && k.step(true, true, false, true, 60000) && !k.step(true, true, false, false, 120001)); // une minute sans rien
    }
    { // panneau d'un prereglage
        using namespace prereglages; using P = Panel;
        memoire::Memory m; roue::Wheel w; w.weapon = 7; w.hover = 0; Panel p;
        roue::Spot a; a.slot = 1; a.on = a.kept = 10; a.choices = {10, 11, 0}; roue::Spot b; b.kind = 3; b.slot = 2; b.kept = b.on = 20; b.choices = {20, 21};
        w.spots = {a, b};
        p.show(m, w, 0); OK(p.open() && p.choices == std::vector<int>{save} && p.again(m, w) == P::nothing && p.open()); // vide : enregistrer seulement
        OK(p.accept(m, w) == P::saved && !p.open());
        memoire::keep(w.spots[0], 11);
        p.show(m, w, 0); uint32_t part = 0; OK(p.choices.size() == 3 && p.preview(m, w, w.spots[0], part) && part == 10 && w.spots[0].kept == 11); // apercu, rien de charge
        p.turn(1); OK(p.accept(m, w) == P::nothing && p.state == sure && !p.preview(m, w, w.spots[0], part) && p.accept(m, w) == P::nothing && p.state == menu && m.preset[0][7][1] == 10); // annuler par defaut
        OK(p.again(m, w) == P::loaded && !p.open() && w.spots[0].kept == 10); // deux fois la meme touche
        w.spots[1].choices = {21}; w.spots[1].on = w.spots[1].kept = 21;
        memoire::keep(w.spots[0], 11); p.show(m, w, 0);
        OK(p.again(m, w) == P::nothing && p.state == problem && p.missing.size() == 1 && p.missing[0].part == 20 && w.spots[0].kept == 11);
        OK(p.accept(m, w) == P::partly && w.spots[0].kept == 10 && w.spots[1].kept == 21);
        p.show(m, w, 0); p.turn(-1); OK(p.accept(m, w) == P::nothing && p.state == naming);
        for (const wchar_t c : std::wstring(L" \u00e9t\u00e9X\b ")) p.type(c);
        OK(p.named(m, w) == P::renamed && p.state == menu && p.name(m, w) == "\xC3\xA9t\xC3\xA9");
        m.path = L"memoire-test.txt"; OK(m.save()); memoire::Memory n; FILE* f = fopen("memoire-test.txt", "r"); if (f) { n.load(f); fclose(f); } remove("memoire-test.txt");
        OK(n.title[0] == m.title[0] && n.preset[0] == m.preset[0]);
        w.spots[0].choices.clear(); w.spots[0].on = 0; w.spots[0].kind = 0; w.shop = {7}; uint32_t base = 0; OK(w.why(w.spots[0], 10, base) == roue::Wheel::absent); // jamais achetee : dit avant tout le reste
        montage::Record had; const uint32_t item = 10, slot = 1; memcpy(had.b + 0x10, &item, 4); memcpy(had.b + 0x24, &slot, 4); w.bought_ = {had};
        OK(w.why(w.spots[0], 10, base) == roue::Wheel::adapter);
    }
    printf("%d echec(s)\n", bad);
    return bad;
}
