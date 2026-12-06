#pragma once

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

inline Arena *initArena(Camera3D &camera) {
    Arena *arena = new Arena();

    std::string cube = "/models/obj/cube.obj";
    std::string ball = "/models/obj/ball.obj";
    arena->loadMeshAssets({cube, ball});

    int golfBallNormal = arena->loadTexture("/textures/golfBall.png");

    std::string terrain = "terrain";
    TerrainGenerator terrainGenerator(100);
    arena->addMeshAsset(terrain, terrainGenerator.view());

    std::string gravity = "gravity";
    arena->addForce(gravity, FunctionalForce([](const State &s) {
                        return ForceResult{
                            raylib::Vector3(0, -9.8, 0) * s.mass,
                            raylib::Vector3::Zero(),
                        };
                    }));

    // TODO magnus force

    std::string stroke = "stroke";
    arena->addForce(stroke, StrokeForce(arena->game.stroke));

    State state;
    state.restitution = 0.1;
    state.friction = 0.5;
    state.position = raylib::Vector3(-1, 10, 0);
    state.orientation = Mat3::fromQuaternion(QuaternionFromAxisAngle(
        raylib::Vector3(1, 0, 1).Normalize(), 30 * DEG2RAD
    ));
    arena->addEntity(
        state,
        MeshCollider{},
        MeshGraphics{
            BlinnPhongShader::Material::fromColor(raylib::Color::Blue()),
        },
        {gravity},
        cube
    );

    state = State();
    state.scale = 0.5;
    state.restitution = 0.4;
    state.friction = 0.5;
    state.drag = 0.05;
    state.position = raylib::Vector3(1, 10, 0);
    BlinnPhongShader::Material ballMaterial =
        BlinnPhongShader::Material::fromColor(raylib::Color::RayWhite());
    ballMaterial.normalMap = golfBallNormal;
    int ballId = arena->addEntity(
        state,
        SphereCollider{},
        MeshGraphics{ballMaterial},
        {gravity, stroke},
        ball
    );

    state = State();
    state._static = true;
    state.restitution = 0.1;
    state.friction = 0.8;
    state.drag = 0.075;
    state.mass = 100;
    arena->addEntity(
        state,
        MeshCollider{},
        MeshGraphics{
            BlinnPhongShader::Material::fromColor(raylib::Color::DarkGreen()),
        },
        {},
        terrain
    );

    arena->addListener([&camera, ballId](const Arena &arena) {
        raylib::Vector3 pos = arena.entities[ballId].position;
        raylib::Vector3 cPos = camera.position;
        raylib::Vector3 cTarget = camera.target;

        raylib::Vector3 diff = pos - cTarget;
        cPos += diff;
        camera.position = cPos;
        camera.target = pos;
    });

    // state = State();
    // state._static = true;
    // state.restitution = 0.1;
    // state.friction = 0.8;
    // state.drag = 0.075;
    // state.mass = 100;
    // state.position = raylib::Vector3(0, -5, 0);
    // arena->addEntity(
    //     state,
    //     PlaneCollider{},
    //     PlaneGraphics{
    //         BlinnPhongShader::Material::fromColor(raylib::Color::DarkGreen()),
    //     },
    //     {}
    // );

    // state = State();
    // state._static = true;
    // state.restitution = 0.1;
    // state.scale = 5;
    // state.mass = 1;
    // state.position = raylib::Vector3(0, -5, 0);
    // arena->addEntity(
    //     state,
    //     MeshCollider{},
    //     MeshGraphics{
    //         BlinnPhongShader::Material::fromColor(raylib::Color::Red()),
    //     },
    //     {},
    //     cube
    // );

    return arena;
}