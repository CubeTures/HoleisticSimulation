#pragma once

#include <string>

#include "Texture.hpp"
#include "game/Stroke.hpp"
#include <raylib.h>

struct Club {
    Stroke::Club type;
    std::string name;
    raylib::Texture gauge;

    Club(
        Stroke::Club type,
        const std::string &name,
        const std::string &gaugeFilename
    )
        : type(type), name(name), gauge(std::string(RES_DIR) + gaugeFilename) {
        gauge.SetFilter(TEXTURE_FILTER_BILINEAR);
    }
};
