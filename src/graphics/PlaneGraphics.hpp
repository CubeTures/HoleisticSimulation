#pragma once

#include "Vector2.hpp"
#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>

#include "graphics/BaseGraphics.hpp"
#include "structures/State.hpp"

class PlaneGraphics : public BaseGraphics {
  public:
    raylib::Vector2 tiling{1, 1};

    void draw(const State &state, const ::Texture2D &diffuse) const {
        ::Matrix transform = state.orientation.toMatrix(state.position);
        rlPushMatrix();
        {
            rlMultMatrixf(MatrixToFloat(transform));
            rlScalef(1200, 1, 60);

            rlSetTexture(diffuse.id);
            rlBegin(RL_QUADS);
            {
                rlColor4ub(255, 255, 255, 255);
                rlNormal3f(0, 1, 0);

                rlTexCoord2f(0, 0);
                rlVertex3f(-0.5f, 0, -0.5f);
                rlTexCoord2f(0, tiling.y);
                rlVertex3f(-0.5f, 0, 0.5f);
                rlTexCoord2f(tiling.x, tiling.y);
                rlVertex3f(0.5f, 0, 0.5f);
                rlTexCoord2f(tiling.x, 0);
                rlVertex3f(0.5f, 0, -0.5f);
            }
            rlEnd();
            rlSetTexture(0);
        }
        rlPopMatrix();
    }
};
