#pragma once
#include "touches.hpp"
namespace qmw {
struct Options {
    bool fiche, stabiliser;
    static Options depuisIni(const char* ini) {
        return {touches::option(ini,"Options","FicheDissimulee",true),
                touches::option(ini,"Options","AntiClignotement",true)};
    }
};
}
