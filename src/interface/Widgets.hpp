#pragma once

#include <cmath>
#include <utility>

#include "Color.hpp"
#include "Rectangle.hpp"
#include "Vector2.hpp"
#include <raylib.h>

struct Theme {
    static constexpr raylib::Color PANEL = {12, 22, 16, 215};
    static constexpr raylib::Color BOX = {36, 104, 54, 255};
    static constexpr raylib::Color TEXT = {245, 245, 240, 255};
    static constexpr raylib::Color MARKER = {226, 58, 52, 255};
    static constexpr raylib::Color GUIDE = {226, 58, 52, 128};
    static constexpr raylib::Color LOCKED = {244, 196, 64, 255};
    static constexpr raylib::Color KEY = {14, 30, 20, 230};
    static constexpr raylib::Color TRACK = {255, 255, 255, 50};
    static constexpr raylib::Color GAUGE_FILLED = {255, 255, 255, 255};
    static constexpr raylib::Color GAUGE_EMPTY = {255, 255, 255, 64};

    static constexpr int FONT_SIZE = 20;
    static constexpr int READOUT_FONT_SIZE = 30;
    static constexpr int MARGIN = 8;
    static constexpr int TEXT_INSET = 12;
    static constexpr int READOUT_INSET = 10;
    static constexpr int KEY_SIZE = 30;
    static constexpr float KEY_RADIUS = KEY_SIZE / 4.0f;
    static constexpr float BOX_RADIUS = 14.0f;
    static constexpr float PANEL_RADIUS = 22.0f;
    static constexpr int CORNER_SEGMENTS = 8;
    static constexpr float LINE_THICKNESS = 2.0f;
};

class Widgets {
  private:
    static float roundness(raylib::Rectangle rect, float radius) {
        return radius * 2 / std::fmin(rect.width, rect.height);
    }

    static void drawRounded(
        raylib::Rectangle rect,
        float radius,
        raylib::Color color
    ) {
        ::DrawRectangleRounded(
            rect, roundness(rect, radius), Theme::CORNER_SEGMENTS, color
        );
    }

  public:
    static void drawPanel(raylib::Rectangle rect) {
        drawRounded(rect, Theme::PANEL_RADIUS, Theme::PANEL);
    }

    static void drawBox(raylib::Rectangle rect) {
        drawRounded(rect, Theme::BOX_RADIUS, Theme::BOX);
    }

    static void drawText(const char *text, int x, int y, int fontSize) {
        ::DrawText(text, x, y, fontSize, Theme::TEXT);
    }

    static void drawTitle(raylib::Rectangle box, const char *title) {
        drawText(
            title,
            box.x + Theme::TEXT_INSET,
            box.y + Theme::TEXT_INSET,
            Theme::FONT_SIZE
        );
    }

    static void drawReadout(raylib::Rectangle box, const char *text) {
        drawText(
            text,
            box.x + Theme::TEXT_INSET,
            box.y + box.height - Theme::READOUT_FONT_SIZE -
                Theme::READOUT_INSET,
            Theme::READOUT_FONT_SIZE
        );
    }

    static void drawKey(
        raylib::Vector2 position,
        const char *key,
        bool active
    ) {
        raylib::Rectangle rect(
            position.x, position.y, Theme::KEY_SIZE, Theme::KEY_SIZE
        );
        drawRounded(
            rect, Theme::KEY_RADIUS, active ? Theme::LOCKED : Theme::KEY
        );
        int keyWidth = ::MeasureText(key, Theme::FONT_SIZE);
        ::DrawText(
            key,
            position.x + (Theme::KEY_SIZE - keyWidth) / 2,
            position.y + (Theme::KEY_SIZE - Theme::FONT_SIZE) / 2 + 1,
            Theme::FONT_SIZE,
            active ? Theme::KEY : Theme::TEXT
        );
    }

    static raylib::Vector2 keyCorner(raylib::Rectangle box) {
        return {
            box.x + box.width - Theme::KEY_SIZE - Theme::MARGIN,
            box.y + box.height - Theme::KEY_SIZE - Theme::MARGIN
        };
    }

    static raylib::Vector2 keyBottomCenter(raylib::Rectangle box) {
        return {
            box.x + (box.width - Theme::KEY_SIZE) / 2,
            box.y + box.height - Theme::KEY_SIZE - Theme::MARGIN
        };
    }

    // direction: -1 points left, 1 points right
    static void drawArrow(
        raylib::Vector2 center,
        float length,
        int direction,
        bool active
    ) {
        float half = length / 2;
        raylib::Vector2 tip = {center.x + direction * half, center.y};
        raylib::Vector2 upper = {center.x - direction * half, center.y - half};
        raylib::Vector2 lower = {center.x - direction * half, center.y + half};
        // raylib only draws counter-clockwise triangles
        if (direction < 0) {
            std::swap(upper, lower);
        }
        ::DrawTriangle(tip, upper, lower, active ? Theme::LOCKED : Theme::TEXT);
    }
};
