#pragma once
#include "touches.hpp"
namespace qmw {
struct Options {
    bool fiche, stabiliser;
    static Options depuisIni(const char* ini) {
        return {settings::flag(ini,"Display","HiddenGunStats"),
                settings::flag(ini,"Advanced","LimitWheelTo60FPS")};
    }
};
}
