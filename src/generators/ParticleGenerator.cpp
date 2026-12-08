#include "generators/ParticleGenerator.hpp"

#include <cmath>

#include "Color.hpp"
#include "lib/Random.hpp"

#include "arenas/Arena.hpp"
#include "colliders/Collider.hpp"
#include "graphics/NoneGraphics.hpp"
#include "graphics/SphereGraphics.hpp"
#include "shaders/ParticleShader.hpp"

ParticleGenerator::ParticleGenerator(
    Arena &arena,
    Options options,
    std::vector<std::string> particleForces
)
    : options(options), particleForces(particleForces) {
    particles.reserve(options.limit);

    size_t first = arena.entities.size();
    for (size_t i = 0; i < options.limit; i++) {
        State state;
        state._active = false;
        arena.addEntity(
            state, NoneCollider{}, NoneGraphics{}, {particleForces}
        );
        particles.push_back({first + i, -1});
    }
}

void ParticleGenerator::step(Arena &arena, double dt) {
    for (size_t i = 0; i < particles.size(); i++) {
        Particle &p = particles[i];
        p.lifetime -= dt;

        if (p.lifetime < 0) {
            State state;
            state._active = false;
            arena.editEntity(
                state, NoneCollider{}, NoneGraphics{}, {}, p.index
            );
        } else {
            State &s = arena.entities[p.index];
            s.scale = (p.lifetime / p.ogLifetime) * p.ogScale;
        }
    }
}

raylib::Color randomColor() {
    std::uniform_real_distribution<float> hue(0.0f, 360.0f);
    std::uniform_real_distribution<float> sat(0.25f, 0.45f);
    std::uniform_real_distribution<float> val(0.9f, 1.0f);
    return raylib::Color::FromHSV(
        hue(Random::gen()), sat(Random::gen()), val(Random::gen())
    );
}

void ParticleGenerator::burst(
    Arena &arena,
    raylib::Vector3 position,
    std::optional<raylib::Color> color
) {
    int spawned = 0;
    int cap = options.capped ? std::sqrt(options.limit / 2.0f) : options.limit;
    std::uniform_real_distribution<float> dist(0, 1);
    for (size_t i = 0; i < particles.size() && spawned < cap; i++) {
        Particle &p = particles[i];
        if (p.lifetime < 0) {
            p.ogScale = 0.15 + dist(Random::gen()) * 0.1f;
            p.ogLifetime = options.lifespan + (dist(Random::gen()) - 0.5f) * 2;
            p.lifetime = p.ogLifetime;

            State state;
            state.scale = p.ogScale;
            state.mass = 10;
            state.position = position;
            float x = (dist(Random::gen()) - 0.5f) * 8;
            float y =
                options.velocity.x + dist(Random::gen()) * options.velocity.y;
            float z = (dist(Random::gen()) - 0.5f) * 8;
            state.velocity = raylib::Vector3(x, y, z);
            state.layer = Layer::Particle;
            state.mask = Layer::All & ~Layer::Ball & ~Layer::Particle;
            arena.editEntity(
                state,
                SphereCollider{},
                SphereGraphics{ParticleShader::Material(
                    color.has_value() ? color.value() : randomColor()
                )},
                {particleForces},
                p.index
            );

            spawned += 1;
        }
    }
}