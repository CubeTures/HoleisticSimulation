#pragma once

#include <cmath>

#include "Color.hpp"
#include "Constants.hpp"
#include "Vector2.hpp"
#include "game/Game.hpp"
#include "interface/StrokePicker.hpp"
#include <raylib.h>

#include "system/Controller.hpp"

class GUI {
  private:
    bool enabled = false;
    StrokePicker picker;

    raylib::Color backgroundColor = raylib::Color::White().Fade(0.75f);
    raylib::Color turfColor = raylib::Color::DarkGreen();
    raylib::Color ballColor = raylib::Color::RayWhite();
    raylib::Color labelColor = raylib::Color::RayWhite();
    raylib::Color pointColor = raylib::Color::Red();
    raylib::Color barColor = raylib::Color::White();

    void drawBox(int x, int y, int width, int height, const char *label) {
        turfColor.DrawRectangle(x, y, width, height);
        int labelWidth = ::MeasureText(label, LABEL_FONT_SIZE);
        ::DrawText(
            label,
            x + width - labelWidth - LABEL_MARGIN,
            y + height - LABEL_FONT_SIZE - LABEL_MARGIN,
            LABEL_FONT_SIZE,
            labelColor
        );
    }

    void drawReadout(int x, int y, int height, float value, int decimals = 2) {
        ::DrawText(
            ::TextFormat("%.*f", decimals, value),
            x + LABEL_MARGIN,
            y + height - LABEL_FONT_SIZE - LABEL_MARGIN,
            LABEL_FONT_SIZE,
            labelColor
        );
    }

    // direction: -1 points left, 1 points right
    void drawArrow(int centerX, int centerY, int length, int direction) {
        float half = length / 2.0f;
        float tipX = centerX + direction * half;
        float baseX = centerX - direction * half;

        raylib::Vector2 tip = {tipX, (float)centerY};
        raylib::Vector2 upper = {baseX, centerY - half};
        raylib::Vector2 lower = {baseX, centerY + half};
        // raylib only draws counter-clockwise triangles
        if (direction < 0) {
            ::DrawTriangle(tip, lower, upper, labelColor);
        } else {
            ::DrawTriangle(tip, upper, lower, labelColor);
        }
    }

    void drawPowerBar(int x, int y, int width, int height) {
        int barX = x + POWER_BAR_INSET;
        int barWidth = width - POWER_BAR_INSET * 2;
        int barHeight = height / 3;
        int barY = y + (height - barHeight) / 2;
        barColor.DrawRectangle(barX, barY, barWidth, barHeight);
        pointColor.DrawRectangle(
            barX, barY, barWidth * picker.getFill(), barHeight
        );
    }

    void drawPoint(
        raylib::Vector2 center,
        float ballRadius,
        raylib::Vector2 point
    ) {
        ::DrawCircleV(
            {center.x + point.x * ballRadius, center.y - point.y * ballRadius},
            picker.getPointRadius() * ballRadius,
            pointColor
        );
    }

    void drawSpinner(raylib::Vector2 center, float ballRadius) {
        // raylib angles run clockwise on screen, theta counter-clockwise
        float angle = -picker.getTheta() * RAD2DEG;
        float halfWidth = SPINNER_WIDTH * picker.getSizeScale() / 2;
        ::DrawCircleSector(
            center,
            ballRadius * SPINNER_OVERSHOOT,
            angle - halfWidth,
            angle + halfWidth,
            0,
            pointColor
        );
    }

  public:
    static constexpr int SQUARE_COUNT = 3;
    static constexpr const char *SQUARE_LABELS[SQUARE_COUNT] = {"A", "S", "D"};
    static constexpr int LABEL_FONT_SIZE = 20;
    static constexpr int LABEL_MARGIN = 8;
    static constexpr float SPINNER_OVERSHOOT = 1.15f;
    static constexpr float SPINNER_WIDTH = 20.0f; // degrees
    static constexpr int POWER_BAR_INSET = 65;

    void listen(double dt, Game &game, Controller &controller) {
        if (IsKeyPressed(KEY_TAB)) {
            controller.toggle();
            enabled = !enabled;
        }

        if (!enabled) {
            return;
        }

        if (IsKeyPressed(KEY_A)) {
            picker.stopVertical();
        }
        if (IsKeyPressed(KEY_S)) {
            picker.stopHorizontal();
        }
        if (IsKeyPressed(KEY_D)) {
            picker.stopSpin();
        }
        if (IsKeyPressed(KEY_W)) {
            picker.stopPower();
        }

        picker.update(dt);
        if (picker.done()) {
            game.stroke.set(
                picker.getVertical(),
                picker.getHorizontal(),
                picker.getTheta(),
                picker.getFill()
            );
            picker.reset();
            enabled = false;
        }
    }

    void draw(const Game &game) {
        if (!enabled) {
            return;
        }

        int posX = PADDING_X;
        int posY = PADDING_Y;
        int width = WINDOW_WIDTH - PADDING_X * 2;
        int height = WINDOW_HEIGHT - PADDING_Y * 2;

        backgroundColor.DrawRectangle(posX, posY, width, height);

        int size = height / 2;
        int gap = (width - SQUARE_COUNT * size) / (SQUARE_COUNT + 1);
        int topY = posY + gap;
        int squareY = posY + height - gap - size;
        int topHeight = squareY - gap - topY;

        int powerX = posX + gap * 3;
        int powerWidth = width - gap * 6;
        drawBox(posX + gap, topY, gap, topHeight, "Q");
        drawBox(powerX, topY, powerWidth, topHeight, "W");
        drawBox(width + posX - gap * 2, topY, gap, topHeight, "E");

        int arrowY = topY + topHeight / 2;
        int arrowLength = gap * 2 / 3;
        drawArrow(posX + gap + gap / 2, arrowY, arrowLength, -1);
        drawArrow(width + posX - gap * 2 + gap / 2, arrowY, arrowLength, 1);

        drawPowerBar(powerX, topY, powerWidth, topHeight);
        drawReadout(powerX, topY, topHeight, picker.getFill());

        raylib::Vector2 point = picker.getLockedPoint();
        float ballRadius = size / 3.0f;
        for (int i = 0; i < SQUARE_COUNT; i++) {
            int squareX = posX + gap + i * (size + gap);
            raylib::Vector2 center = {
                squareX + size / 2.0f, squareY + size / 2.0f
            };
            drawBox(squareX, squareY, size, size, SQUARE_LABELS[i]);
            ::DrawCircleV(center, ballRadius, ballColor);

            switch (i) {
            case 0: {
                float y = picker.getVertical();
                drawPoint(center, ballRadius, {point.x, y});
                drawReadout(squareX, squareY, size, y);
                break;
            }
            case 1: {
                float x = picker.getHorizontal();
                drawPoint(center, ballRadius, {x, point.y});
                drawReadout(squareX, squareY, size, x);
                break;
            }
            case 2: {
                float degrees = std::floor(picker.getTheta() * RAD2DEG);
                drawSpinner(center, ballRadius);
                drawReadout(squareX, squareY, size, degrees, 0);
                break;
            }
            }
        }
    }
};
