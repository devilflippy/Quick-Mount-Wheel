// The settings file: today's template, the upgrade of an older file, and the page of Kerosene on a pretend menu.
// Only temporary files. No game installation or user settings required.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "menu_rows.hpp"
#include "touches.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
namespace fs=std::filesystem;
static std::string read(const fs::path& p){std::ifstream in(p,std::ios::binary);return {std::istreambuf_iterator<char>(in),{}};}
static void write(const fs::path& p,const std::string& t){std::ofstream(p,std::ios::binary)<<t;WritePrivateProfileStringA(nullptr,nullptr,nullptr,p.string().c_str());}
static std::string with(std::string t,const std::string& a,const std::string& b){const auto at=t.find(a);assert(at!=t.npos);return t.replace(at,a.size(),b);}
static fs::path g_dir;
static std::string g_ini;
static fs::path kModel="mods/QuickMountWheel/QuickMountWheel.default.ini";
static bool upgrade(const std::string& old){
    for(const auto& f:fs::directory_iterator(g_dir))fs::remove(f);
    write(g_ini,old);
    return settings::upgrade(g_ini.c_str(),fs::path(g_ini).wstring(),kModel.wstring(),L"test");
}
static std::string now(const char* s,const char* k){return settings::text(g_ini.c_str(),s,k);}
// ---- a pretend Kerosene
struct Item{char kind;KeroMenu menu;std::string label,text;float value,low,high;std::vector<std::string> options;void* fn;void* user;bool visible=true;};
static std::vector<Item> g_items;static std::vector<std::string> g_menus,g_notes;
static KeroItem put(Item i){g_items.push_back(i);return (KeroItem)g_items.size();}
static KeroseneApiV1 pretend(){
    KeroseneApiV1 a{};a.size=sizeof a;a.abi_major=KEROSENE_ADDON_ABI_MAJOR;
    a.menu_create=[](void*,const char* t)->KeroMenu{g_menus.push_back(t);return (KeroMenu)g_menus.size();};
    a.add_header=[](void*,KeroMenu m,const char* l){return put({'h',m,l});};
    a.add_link=[](void*,KeroMenu m,const char* l,const char*,KeroMenu){return put({'p',m,l});};
    a.add_toggle=[](void*,KeroMenu m,const char* l,const char*,int32_t v,KeroToggleFn f,void* u){return put({'t',m,l,"",(float)v,0,1,{},(void*)f,u});};
    a.add_int=[](void*,KeroMenu m,const char* l,const char*,int32_t v,int32_t lo,int32_t hi,int32_t,const char*,KeroIntFn f,void* u){return put({'i',m,l,"",(float)v,(float)lo,(float)hi,{},(void*)f,u});};
    a.add_float=[](void*,KeroMenu m,const char* l,const char*,float v,float lo,float hi,float,const char*,KeroFloatFn f,void* u){return put({'f',m,l,"",v,lo,hi,{},(void*)f,u});};
    a.add_list=[](void*,KeroMenu m,const char* l,const char*,const char* const* o,uint32_t n,int32_t v,KeroIntFn f,void* u){return put({'l',m,l,"",(float)v,0,(float)n-1,{o,o+n},(void*)f,u});};
    a.add_text_input=[](void*,KeroMenu m,const char* l,const char*,const char*,const char* v,KeroStringFn f,void* u){return put({'s',m,l,v,0,0,0,{},(void*)f,u});};
    a.item_set_visible=[](void*,KeroItem i,int32_t v)->int32_t{g_items.at(i-1).visible=v!=0;return 0;};
    a.item_set_text=[](void*,KeroItem i,const char* t)->int32_t{g_items.at(i-1).text=t;return 0;};
    a.item_set_int=[](void*,KeroItem i,int32_t v)->int32_t{g_items.at(i-1).value=(float)v;return 0;};
    a.notify=[](void*,const char* t){g_notes.push_back(t);};
    return a;
}
static Item& item(const char* menu,const char* label){for(Item& i:g_items)if(g_menus.at(i.menu-1)==menu&&i.label==label)return i;printf("missing %s / %s\n",menu,label);assert(false);abort();}
static void choose(Item& i,int v){((KeroIntFn)i.fn)(i.user,v);}
static void type(Item& i,const char* t){((KeroStringFn)i.fn)(i.user,t);}
static int g_changes=0;
static KeroseneApiV1 g_menu;
static void page(std::vector<kerosene::Row>(*rows)()){
    g_items.clear();g_menus.clear();g_notes.clear();g_menu=pretend();
    const kerosene::Host host{"test","Test","1",g_ini.c_str(),[](const std::string& t){return t;},rows,
        [](const char* s,const char*,const std::string& t){return touches::known(t,!strcmp(s,"Controller"));},[](const char*,const char*){++g_changes;}};
    assert(kerosene::start(&g_menu,host)==KEROSENE_OK);
    assert(g_menus.size()<=32);
}
// every setting is in the template with its default value, and every line of the template is a setting
static void template_matches(std::set<std::string> absent){
    const std::string model=kModel.string();
    std::set<std::string> seen;
    std::string section,line;std::ifstream in(kModel);
    while(std::getline(in,line)){
        if(!line.empty()&&line.back()=='\r')line.pop_back();
        assert(std::all_of(line.begin(),line.end(),[](char c){return (unsigned char)c<128;}));
        if(!line.empty()&&line[0]=='['){assert(line.back()==']');section=line.substr(1,line.size()-2);continue;}
        if(line.empty()||line[0]==';')continue;
        const auto sign=line.find(" = ");assert(sign!=line.npos);
        const std::string key=line.substr(0,sign),value=line.substr(sign+3);
        const auto* e=settings::find(section.c_str(),key.c_str());
        if(!e){printf("unknown %s/%s\n",section.c_str(),key.c_str());assert(false);}
        if(strcmp(e->key,"*")&&value!=e->usual){printf("default of %s/%s\n",section.c_str(),key.c_str());assert(false);}
        assert(seen.insert(section+"/"+key).second);
    }
    for(const auto& e:settings::kEntries)if(strcmp(e.key,"*")&&!seen.count(std::string(e.section)+"/"+e.key)&&!absent.count(std::string(e.section)+"/"+e.key)){printf("not in the template: %s/%s\n",e.section,e.key);assert(false);}
}
static void rows_match(){
    for(const auto& r:menu::kRows){
        assert(strlen(r.label)<96&&strlen(r.help)<300&&!strstr(r.label," = ")&&!strstr(r.help," = "));
        if(!*r.section)continue;
        const auto* e=settings::find(r.section,r.key);
        if(!e){printf("row without setting %s/%s\n",r.section,r.key);assert(false);}
        float n;bool b;
        switch(r.kind){
        case kerosene::Kind::onoff:assert(settings::as_switch(e->usual,b));break;
        case kerosene::Kind::whole:case kerosene::Kind::real:assert(settings::as_number(e->usual,r.low,r.high,n));break;
        case kerosene::Kind::typed:assert(touches::known(e->usual,!strcmp(r.section,"Controller")));break;
        case kerosene::Kind::list:{bool found=false;for(auto& c:kerosene::split(r.choices,'|'))found|=c.starts_with(std::string(e->usual)+"=");assert(found);break;}
        default:assert(false);
        }
    }
}
static void temporary(){
    wchar_t t[MAX_PATH]{},d[MAX_PATH]{};GetTempPathW(MAX_PATH,d);assert(GetTempFileNameW(d,L"opt",0,t));
    fs::remove(t);fs::create_directory(t);g_dir=t;g_ini=(g_dir/"Test.ini").string();
}

int main(){
    temporary();
    template_matches({"Controller/Preset2","Controller/Preset3","Controller/PreviousSlot","Controller/NextSlot","Advanced/PhotoIcons"});
    rows_match();
    const std::string old=read("tests/reglages-1.0.3.ini"),model=read(kModel);
    // the published 1.0.3 file, untouched, becomes the template
    assert(upgrade(old)&&read(g_ini)==model&&read(g_dir/"Test.before-test.ini")==old);
    assert(!settings::upgrade(g_ini.c_str(),fs::path(g_ini).wstring(),kModel.wstring(),L"test"));
    // a player's own values
    std::string mine=with(with(with(with(with(with(old,"Prereglages = 1","Prereglages = 0 ; non"),"AdB FRA = armurerie","AdB FRA = terrain"),"MouseSensitivity = 100","MouseSensitivity = 140"),
        "Fermer = Ctrl, Esc","Fermer = Echap, MoletteBas"),"Lampe = DpadUp","Lampe = None"),"Zone = 4","Zone = 2");
    write(g_ini,mine);assert(now("Customize","Presets")=="0"&&now("Keyboard","Close")=="Esc, WheelDown"&&now("OpticMounts","AdB FRA")=="field"); // read even without the upgrade
    assert(upgrade(mine)&&read(g_dir/"Test.before-test.ini")==mine);
    assert(now("Customize","Presets")=="0"&&now("OpticMounts","AdB FRA")=="field"&&now("OpticMounts","BZI Vatra")=="shop"&&now("Mouse","MouseSensitivity")=="140");
    assert(now("Keyboard","Close")=="Esc, WheelDown"&&now("Controller","Flashlight")=="None"&&now("Keyboard","Flashlight")=="Up"&&now("Preview","Position")=="2"&&now("Preview","Light")=="1");
    assert(read(g_ini).find("Prereglages")==std::string::npos);
    // the sections of 1.0.1, and today's trial of the trunk
    assert(upgrade("[Options]\r\nVerrouViseur=0\r\nDernierePiece=0\r\n[Touches]\r\nSouris=0\r\nDernierePiece=G\r\n[Arme3D]\r\nLampe=0\r\n[Options.Customization.Workshop]\r\nCoffreSeulement=1\r\n"));
    assert(now("Customize","LockFirstOptic")=="0"&&now("Customize","RestorePart")=="0"&&now("Keyboard","RestorePart")=="G"&&now("Mouse","MouseSelection")=="0"&&now("Preview","Light")=="0"&&now("Customize","TrunkOnly")=="1");
    // no template, or an older one: the file stays as it is
    write(g_ini,mine);kModel="absent.ini";assert(!upgrade(mine)&&read(g_ini)==mine);kModel="tests/reglages-1.0.3.ini";assert(!upgrade(mine)&&read(g_ini)==mine);
    // wrong values give the default one
    write(g_ini,"[General]\n[Customize]\nPresets = maybe\n[Mouse]\nMouseSensitivity = 5000\n[Preview]\nSize = 0,5\n");
    assert(settings::flag(g_ini.c_str(),"Customize","Presets")&&settings::number(g_ini.c_str(),"Mouse","MouseSensitivity",25,1000)==100&&settings::number(g_ini.c_str(),"Preview","Size",.3f,1)==.5f);
    touches::Keys k;k.load(g_ini.c_str(),nullptr);assert(k.refused.empty()&&k.of[touches::fermer].size()==2&&k.pad[touches::preset1].size()==1);
    // the game opens Customize with A / Cross; files written up to 1.1.0 still say RT
    assert(k.pad[touches::ouvrir]==std::vector<int>{manette::A});
    write(g_ini,"[General]\n[Controller]\nOpenCustomize = RT\n");k.load(g_ini.c_str(),nullptr);assert(k.pad[touches::ouvrir].size()==2&&k.pad[touches::ouvrir][0]==manette::A);
    write(g_ini,"[General]\n[Controller]\nOpenCustomize = X\n");k.load(g_ini.c_str(),nullptr);assert(k.pad[touches::ouvrir]==std::vector<int>{manette::X});
    // the page
    write(g_ini,model);
    page([]{return std::vector<kerosene::Row>(std::begin(menu::kRows),std::end(menu::kRows));});
    choose(item("Test","Only at the trunk"),1);assert(now("Customize","TrunkOnly")=="1"&&g_changes==1);
    choose(item("3D preview","Position"),1);assert(now("Preview","Position")=="2");
    type(item("Keyboard","Confirm"),"Enter, F5");assert(now("Keyboard","Confirm")=="Enter, F5"&&g_notes.empty());
    type(item("Keyboard","Confirm"),"Banana");assert(now("Keyboard","Confirm")=="Enter, F5"&&g_notes.size()==1&&item("Keyboard","Confirm").text=="Enter, F5");
    type(item("Controller","Confirm"),"Cross");assert(now("Controller","Confirm")=="Cross");
    settings::set(g_ini.c_str(),"Preview","LightStrength","40");kerosene::refresh("Preview","LightStrength");assert(item("3D preview","Light strength").value==40);
    assert(read(g_ini).find("; 1: Customize only opens in the trunk")!=std::string::npos); // comments stay
    kerosene::stop();
    fs::remove_all(g_dir);puts("Settings OK");
}
