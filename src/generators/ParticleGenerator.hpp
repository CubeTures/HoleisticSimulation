#pragma once

#include <optional>
#include <string>
#include <vector>

#include "Color.hpp"
#include "Vector2.hpp"
#include "Vector3.hpp"

// forward reference
class Arena;

class ParticleGenerator {
  public:
    enum Mode {
        CONTINUOUS,
        BURST,
    };

    struct Options {
        Mode mode = CONTINUOUS;
        int limit = 20;
        float speed = 2; // only for continuous
        double lifespan = 5;
        raylib::Vector2 velocity{1.0f, 2.0f};
		bool capped = true;
    };

  private:
    struct Particle {
        size_t index;
        double ogScale;
        double ogLifetime;
        double lifetime;
    };

    Options options;
    std::vector<std::string> particleForces;
    std::vector<Particle> particles;

  public:
    ParticleGenerator(
        Arena &arena,
        Options options,
        std::vector<std::string> particleForces
    );
    void step(Arena &arena, double dt);
    void burst(
        Arena &arena,
        raylib::Vector3 position,
        std::optional<raylib::Color> color
    );
};