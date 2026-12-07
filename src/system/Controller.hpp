#pragma once

#include "Camera3D.hpp"
#include "Vector3.hpp"
#include <raylib.h>
#include <rcamera.h>

class Controller {
  private:
    bool enabled = true;

    raylib::Camera3D &camera;
    double speed;
    raylib::Vector3 worldUp;

  public:
    Controller(raylib::Camera3D &camera, double speed)
        : camera(camera), speed(speed), worldUp(camera.up) {
        DisableCursor();
    }

    void listen(double dt) {
        camera.Update(CAMERA_THIRD_PERSON);
        camera.up = worldUp;

        if (!enabled) {
            return;
        }

        double dist = speed * dt;
        if (IsKeyDown(KEY_SPACE)) {
            CameraMoveUp(&camera, dist);
        }
        if (IsKeyDown(KEY_LEFT_SHIFT)) {
            CameraMoveUp(&camera, -dist);
        }
    }

    void setEnabled(bool enabled) {
        this->enabled = enabled;
    }

    void toggle() {
        enabled = !enabled;
    }
};