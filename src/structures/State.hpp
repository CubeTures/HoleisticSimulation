#pragma once

// #include "Quaternion.hpp"
#include "Vector3.hpp"

#include "colliders/Collider.hpp"
#include "structures/Mat3.hpp"

struct State {
    State()
        : _static(false), _active(true), layer(Layer::Default),
          mask(Layer::All), scale(1.0f), friction(0.0f),
          drag(0.0f), restitution(1.0f), mass(1.0f),
          position(raylib::Vector3::Zero()), velocity(raylib::Vector3::Zero()),
          moment(Mat3::identity()), momentInv(Mat3::identity()),
          orientation(Mat3::identity()), angular(raylib::Vector3::Zero()),
          angularMomentum(raylib::Vector3::Zero()) {
    }

    bool _active;
    bool _static;

    uint32_t layer;
    uint32_t mask;

    float scale;
    float friction;
    float drag;
    float restitution;

    float mass;
    raylib::Vector3 position;
    raylib::Vector3 velocity;

    Mat3 moment, momentInv;
    Mat3 orientation;
    raylib::Vector3 angular, angularMomentum;

    float massInv() const {
        return _static ? 0.0f : 1.0f / mass;
    }

    void updateAngular() {
        angular = momentInv * angularMomentum;
    }
};