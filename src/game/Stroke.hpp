#pragma once

struct Stroke {
  public:
    float vertical, horizontal, angle, strength;
    bool ready;

    void set(float vertical, float horizontal, float angle, float strength) {
        this->vertical = vertical;
        this->horizontal = horizontal;
        this->angle = angle;
        this->strength = strength;
        ready = true;
    }

    void reset() {
        this->vertical = 0;
        this->horizontal = 0;
        this->angle = 0;
        this->strength = 0;
        ready = false;
    }
};
