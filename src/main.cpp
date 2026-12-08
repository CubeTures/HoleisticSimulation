#include <cstdio>
#include <utility>

#include "Constants.hpp"
#include <Camera3D.hpp>
#include <Color.hpp>
#include <Functions.hpp>
#include <Window.hpp>
#include <raylib.h>

#include "arenas/InitArena.hpp"
#include "interface/GUI.hpp"
#include "shaders/InitRenderer.hpp"
#include "system/Clock.hpp"
#include "system/Controller.hpp"

int main() {
    raylib::Window window(WINDOW_WIDTH, WINDOW_HEIGHT);
    raylib::Camera3D camera(
        raylib::Vector3(0, 0, -20), raylib::Vector3(0, 0, 1)
    );
    Controller controller(camera, 10);
    GUI gui;

    Arena *arena = initArena(camera);
    auto renderer = initRenderer();
    Clock clock(window, 60, 600);

    while (!window.ShouldClose()) {
        clock.startLoop();

        if (clock.readyPhysics()) {
            arena->generate(clock.deltaPhysics());
            arena->stepVelocity(clock.deltaPhysics());
            arena->updateCandidates();
            arena->updateContacts();
            arena->resolveContacts(clock.deltaPhysics());
            arena->stepPositions(clock.deltaPhysics());
            std::swap(arena->entities, arena->next);
            arena->listenPhysics();
            clock.resetPhysics();
        }

        if (clock.readyGraphics()) {
            gui.listen(clock.deltaGraphics(), arena->game, controller);
            controller.listen(clock.deltaGraphics());
            arena->listenGraphics();

            window.BeginDrawing();
            window.ClearBackground(raylib::Color::Black());
            renderer.prepare(*arena, camera);
            camera.BeginMode();

            renderer.draw(*arena, camera);

            camera.EndMode();
            gui.draw(arena->game);
            ::DrawFPS(10, 10);
            window.EndDrawing();
            clock.resetGraphics();
        }

        clock.stopLoop();
    }

    window.Close();
    return 0;
}
