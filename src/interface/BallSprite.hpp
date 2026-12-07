#pragma once

#include <string>

#include "Texture.hpp"
#include "Vector2.hpp"
#include <raylib.h>

class BallSprite {
  private:
    raylib::Texture texture;
    raylib::Vector2 ballCenter;
    float ballRadius;

  public:
    BallSprite(
        const std::string &filename,
        raylib::Vector2 ballCenter,
        float ballRadius
    )
        : texture(std::string(RES_DIR) + filename), ballCenter(ballCenter),
          ballRadius(ballRadius) {
        texture.GenMipmaps();
        texture.SetFilter(TEXTURE_FILTER_TRILINEAR);
    }

    void draw(raylib::Vector2 center, float radius) const {
        float scale = radius / ballRadius;
        ::DrawTexturePro(
            texture,
            {0, 0, (float)texture.width, (float)texture.height},
            {center.x, center.y, texture.width * scale, texture.height * scale},
            ballCenter * scale,
            0,
            WHITE
        );
    }
};
