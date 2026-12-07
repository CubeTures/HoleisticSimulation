#pragma once

#include <algorithm>
#include <cmath>
#include <utility>

#include "Color.hpp"
#include "Vector3.hpp"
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
#include "generators/TerrainGenerator.hpp"
#include "graphics/MeshGraphics.hpp"
#include "shaders/BlinnPhongShader.hpp"
#include "structures/State.hpp"

inline Arena *initArena(raylib::Camera3D &camera) {
    Arena *arena = new Arena(camera);

    std::string cube = "/models/obj/cube.obj";
    std::string ball = "/models/obj/ball.obj";
    arena->loadMeshAssets({cube, ball});

    int ballNormal = arena->loadTexture("/textures/ball.png");
    int sandDiffuse = arena->loadTexture("/textures/sand.png");
    int fairwayDiffuse = arena->loadTexture("/textures/fairway.png");
    int roughDiffuse = arena->loadTexture("/textures/fairway.png");
    int trees = arena->loadTexture("/textures/trees.png");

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
    arena->addEntity(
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
    arena->addEntity(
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
    arena->addEntity(
        state, MeshCollider{}, MeshGraphics{roughMaterial}, {}, rough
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
        treesMaterial.diffuseMap = trees;
        arena->addEntity(
            state, PlaneCollider{}, PlaneGraphics{treesMaterial, {5, 1}}, {}
        );
    }

    arena->addListener([&camera, ballId](const Arena &arena) {
        raylib::Vector3 pos = arena.entities[ballId].position;
        raylib::Vector3 cPos = camera.position;
        raylib::Vector3 cTarget = camera.target;

        raylib::Vector3 diff = pos - cTarget;
        cPos += diff;
        camera.position = cPos;
        camera.target = pos;
    });

    return arena;
}