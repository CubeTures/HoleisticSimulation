#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <utility>
#include <variant>

#include "Color.hpp"
#include "Vector3.hpp"
#include "lib/Random.hpp"
#include <Camera3D.hpp>
#include <Functions.hpp>
#include <Window.hpp>
#include <raylib.h>

#include "arenas/Arena.hpp"
#include "colliders/Collider.hpp"
#include "forces/Force.hpp"
#include "forces/ForceResult.hpp"
#include "forces/FunctionalForce.hpp"
#include "forces/StrokeForce.hpp"
#include "generators/ParticleGenerator.hpp"
#include "generators/TerrainGenerator.hpp"
#include "graphics/MeshGraphics.hpp"
#include "shaders/BlinnPhongShader.hpp"
#include "structures/Contact.hpp"
#include "structures/Mat3.hpp"
#include "structures/State.hpp"

inline Arena *initArena(raylib::Camera3D &camera) {
    Arena *arena = new Arena(camera);

    std::string cube = "/models/obj/cube.obj";
    std::string sphere = "/models/obj/sphere.obj";
    std::string ball = "/models/obj/ball.obj";
    std::string flag = "/models/obj/flag.obj";
    std::string arrow = "/models/gltf/arrow/scene.gltf";
    std::string tree = "/models/gltf/tree/scene.gltf";
    arena->loadMeshAssets({cube, sphere, ball, flag, arrow, tree});

    int ballNormal = arena->loadTexture("/textures/ball.png");
    int sandDiffuse = arena->loadTexture("/textures/sand.png");
    int fairwayDiffuse = arena->loadTexture("/textures/fairway.png");
    int roughDiffuse = arena->loadTexture("/textures/fairway.png");
    int treesDiffuse = arena->loadTexture("/textures/trees.png");
    int treeDiffuse = arena->loadTexture("/models/gltf/tree/textures/base.png");
    int flagDiffuse = arena->loadTexture("/textures/flag.png");

    TerrainGenerator *terrainGenerator =
        new TerrainGenerator(100, 12, {-0.6f, 0.2f});
    std::string sand = "sand";
    arena->addMeshAsset(sand, terrainGenerator->view(0));
    std::string fairway = "fairway";
    arena->addMeshAsset(fairway, terrainGenerator->view(1));
    std::string rough = "rough";
    arena->addMeshAsset(rough, terrainGenerator->view(2));

    std::string gravity = "gravity";
    arena->addForce(gravity, FunctionalForce([](const State &s) {
                        return ForceResult{
                            raylib::Vector3(0, -9.8, 0) * s.mass,
                            raylib::Vector3::Zero(),
                        };
                    }));

    std::string wind = "wind";
    arena->addForce(
        wind, FunctionalForce([arena, terrainGenerator](const State &s) {
            constexpr float AIR_DENSITY = 1.225f;
            constexpr float DRAG_COEFFICIENT = 0.0003f;
            constexpr float LIFT_COEFFICIENT = 0.0015f;

            float area = PI * s.scale * s.scale;
            raylib::Vector3 windEnv = arena->game.weather.wind3D();
            raylib::Vector3 rel = s.velocity - windEnv;
            float k = 0.5f * AIR_DENSITY * area;
            float ground = terrainGenerator->heightAt(s.position);
            float height = (s.position.y - ground);
            float t =
                std::clamp((height - s.scale) / (10 - s.scale), 0.0f, 1.0f);

            raylib::Vector3 wind = rel * (-k * DRAG_COEFFICIENT * rel.Length());
            raylib::Vector3 magnus =
                s.angular.CrossProduct(rel) * (k * LIFT_COEFFICIENT * s.scale);
            raylib::Vector3 windAngular =
                s.angular * (-k * DRAG_COEFFICIENT * s.angular.Length());

            return ForceResult{
                (wind + magnus) * t,
                windAngular * t,
            };
        })
    );

    std::string stroke = "stroke";
    arena->addForce(stroke, StrokeForce(arena->game.stroke));

    State state;

    state = State();
    state.scale = 1;
    state.mass = 1;
    state.restitution = 0.4;
    state.friction = 0.6;
    state.drag = 0.35;
    state.position = raylib::Vector3(1, 15, 0);
    state.layer = Layer::Ball;
    BlinnPhongShader::Material ballMaterial =
        BlinnPhongShader::Material::fromColor(raylib::Color::RayWhite());
    ballMaterial.normalMap = ballNormal;
    int ballId = arena->addEntity(
        state,
        SphereCollider{},
        MeshGraphics{ballMaterial},
        {gravity, wind, stroke},
        ball
    );

    state = State();
    state._static = true;
    state.restitution = 0.005;
    state.friction = 1.35;
    state.drag = 1.575;
    state.mass = 100;
    BlinnPhongShader::Material sandMaterial =
        BlinnPhongShader::Material::fromColor(raylib::Color::White());
    sandMaterial.diffuseMap = sandDiffuse;
    int sandId = arena->addEntity(
        state, MeshCollider{}, MeshGraphics{sandMaterial}, {}, sand
    );

    state = State();
    state._static = true;
    state.restitution = 0.2;
    state.friction = 0.5;
    state.drag = 0.275;
    state.mass = 100;
    BlinnPhongShader::Material fairwayMaterial =
        BlinnPhongShader::Material::fromColor(raylib::Color::White());
    fairwayMaterial.diffuseMap = fairwayDiffuse;
    int fairwayId = arena->addEntity(
        state, MeshCollider{}, MeshGraphics{fairwayMaterial}, {}, fairway
    );

    state = State();
    state._static = true;
    state.restitution = 0.01;
    state.friction = 1.0;
    state.drag = 1.0f;
    state.mass = 100;
    BlinnPhongShader::Material roughMaterial =
        BlinnPhongShader::Material::fromColor(
            raylib::Color::Gray(), 0.1f, 0.01f
        );
    roughMaterial.diffuseMap = roughDiffuse;
    int roughId = arena->addEntity(
        state, MeshCollider{}, MeshGraphics{roughMaterial}, {}, rough
    );

    constexpr float rot = 2 * PI;
    std::uniform_real_distribution<float> dist(0, 1);
    for (raylib::Vector3 pos : terrainGenerator->newTreePositions()) {
        float theta = dist(Random::gen()) * rot;
        float cs = std::cos(theta);
        float sn = std::sin(theta);

        state = State();
        state._static = true;
        state.scale = 4 + (dist(Random::gen()) - 0.5f) * 2;
        state.restitution = 0.1;
        state.mass = 100;
        state.position = pos;
        state.orientation = Mat3(cs, 0, sn, 0, 1, 0, -sn, 0, cs);
        BlinnPhongShader::Material treeMaterial =
            BlinnPhongShader::Material::fromColor(
                raylib::Color::White().Lerp(
                    raylib::Color::RayWhite(), dist(Random::gen())
                ),
                0.15,
                0.001,
                2
            );
        treeMaterial.diffuseMap = treeDiffuse;
        arena->addEntity(
            state, MeshCollider{}, MeshGraphics{treeMaterial}, {}, tree
        );
    }

    state = State();
    state._active = false;
    state._static = true;
    state.scale = 12;
    state.restitution = 0.1;
    state.mass = 100;
    BlinnPhongShader::Material flagMaterial =
        BlinnPhongShader::Material::fromColor(raylib::Color::White());
    flagMaterial.diffuseMap = flagDiffuse;
    int flagId = arena->addEntity(
        state, MeshCollider{}, MeshGraphics{flagMaterial}, {}, flag
    );

    state = State();
    state._static = true;
    state.scale = 6;
    int holeId = arena->addEntity(
        state,
        NoneCollider{},
        MeshGraphics{BlinnPhongShader::Material::fromColor(raylib::Color::Black(
        ))},
        {},
        sphere
    );

    state = State();
    state._static = true;
    state.scale = 30;
    state.mass = 100;
    int arrowId = arena->addEntity(
        state,
        NoneCollider{},
        MeshGraphics{BlinnPhongShader::Material::fromColor(raylib::Color::Red())
        },
        {},
        arrow
    );

    for (const auto &[position, yaw] :
         {std::pair<raylib::Vector3, float>{{0, 20, -600}, 0},
          {{0, 20, 588}, 180},
          {{-600, 20, 0}, 90},
          {{588, 20, 0}, -90}}) {
        state = State();
        state._static = true;
        state.restitution = 0.9;
        state.friction = 0;
        state.drag = 0;
        state.mass = 100;
        state.position = position;
        state.orientation = Mat3::fromQuaternion(QuaternionMultiply(
            QuaternionFromAxisAngle({0, 1, 0}, yaw * DEG2RAD),
            QuaternionFromAxisAngle({1, 0, 0}, 90 * DEG2RAD)
        ));
        BlinnPhongShader::Material treesMaterial =
            BlinnPhongShader::Material::fromColor(raylib::Color::White());
        treesMaterial.diffuseMap = treesDiffuse;
        arena->addEntity(
            state, PlaneCollider{}, PlaneGraphics{treesMaterial, {5, 1}}, {}
        );
    }

    ParticleGenerator groundParticles(
        *arena,
        ParticleGenerator::Options{
            ParticleGenerator::BURST, 40, 2, 2, {5, 1}, true
        },
        {gravity}
    );
    int groundParticlesId = arena->generators.size();
    arena->generators.push_back(std::move(groundParticles));

    ParticleGenerator goalParticles(
        *arena,
        ParticleGenerator::Options{
            ParticleGenerator::BURST, 50, 2, 6, {5, 10}, false
        },
        {gravity}
    );
    int goalParticlesId = arena->generators.size();
    arena->generators.push_back(std::move(goalParticles));

    arena->addPhysicsListener([arena,
                               &camera,
                               terrainGenerator,
                               ballId,
                               sandId,
                               fairwayId,
                               roughId,
                               flagId,
                               holeId,
                               arrowId,
                               groundParticlesId,
                               goalParticlesId](const Arena &) {
        const State &ball = arena->entities[ballId];
        Generator &groundGen = arena->generators[groundParticlesId];
        auto *groundParticles = std::get_if<ParticleGenerator>(&groundGen);
        Generator &goalGen = arena->generators[goalParticlesId];
        auto *goalParticles = std::get_if<ParticleGenerator>(&goalGen);

        // flag post
        {

            State &flag = arena->entities[flagId];
            State &hole = arena->entities[holeId];
            State &arrow = arena->entities[arrowId];

            if (!flag._active) {
                flag._active = true;
                flag.position = terrainGenerator->newFlagPosition();
                hole.position = flag.position;
            }

            if (ball.position.Distance(hole.position) <=
                ball.scale + hole.scale) {
                if (goalParticles) {
                    goalParticles->burst(
                        *arena,
                        arena->entities[holeId].position + 0.25f,
                        std::nullopt
                    );
                }

                flag.position = terrainGenerator->newFlagPosition();
                hole.position = flag.position;
            }

            float t = GetTime();
            float cs = std::cos(t);
            float sn = std::sin(t);

            arrow.position = flag.position;
            arrow.position.y += 120 + sn * 10;
            arrow.orientation = Mat3(cs, 0, sn, 0, 1, 0, -sn, 0, cs);
        }

        // particles
        if (groundParticles) {
            const std::vector<std::pair<int, raylib::Color>> options = {
                {fairwayId, raylib::Color::Lime()},
                {roughId, raylib::Color::DarkGreen()}
            };

            for (const Contact &c : arena->contacts) {
                if (c.i != ballId) {
                    continue;
                }

                for (const auto [j, color] : options) {
                    if (c.i == ballId && c.j == j) {
                        raylib::Vector3 proj =
                            ball.velocity.Project({0, -1, 0});
                        if (proj.Length() > 1) {
                            raylib::Vector3 pos = ball.position;
                            pos.y -= ball.scale - 0.25f;
                            groundParticles->burst(*arena, pos, color);
                        }
                    }
                }
            }
        }
    });

    arena->addGraphicsListener([arena,
                                &camera,
                                terrainGenerator,
                                ballId,
                                sandId,
                                fairwayId,
                                roughId,
                                flagId,
                                holeId,
                                arrowId,
                                groundParticlesId](const Arena &) {
        const State &ball = arena->entities[ballId];

        // camera follows ball
        {
            raylib::Vector3 pos = ball.position;
            raylib::Vector3 cPos = camera.position;
            raylib::Vector3 cTarget = camera.target;

            raylib::Vector3 diff = pos - cTarget;
            cPos += diff;
            camera.position = cPos;
            camera.target = pos;
        }
    });

    return arena;
}