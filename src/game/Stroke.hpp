#pragma once

struct Stroke {
  public:
    enum Club {
        DRIVER,
        IRON,
        WEDGE,
        PUTTER,
        NONE
    };

    Club club;
    float vertical, horizontal, angle, strength;
    bool ready;

    void set(
        Club club,
        float vertical,
        float horizontal,
        float angle,
        float strength
    ) {
        this->club = club;
        this->vertical = vertical;
        this->horizontal = horizontal;
        this->angle = angle;
        this->strength = strength;
        ready = true;
    }

    void reset() {
        this->club = NONE;
        this->vertical = 0;
        this->horizontal = 0;
        this->angle = 0;
        this->strength = 0;
        ready = false;
    }
};
