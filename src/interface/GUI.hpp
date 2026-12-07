#pragma once

#include <cmath>
#include <vector>

#include "Constants.hpp"
#include "Rectangle.hpp"
#include "Vector2.hpp"
#include "game/Game.hpp"
#include <raylib.h>

#include "interface/BallSprite.hpp"
#include "interface/Club.hpp"
#include "interface/StrokePicker.hpp"
#include "interface/Widgets.hpp"
#include "system/Controller.hpp"

class GUI {
  private:
    struct Layout {
        raylib::Rectangle panel;
        raylib::Rectangle previousClub;
        raylib::Rectangle power;
        raylib::Rectangle nextClub;
        raylib::Rectangle verticalSpin;
        raylib::Rectangle horizontalSpin;
        raylib::Rectangle angle;
        float ballRadius;
    };

    bool enabled = false;
    StrokePicker picker;
    std::vector<Club> clubs;
    int clubIndex = 0;
    BallSprite sideView;
    BallSprite topView;
    Layout layout;

    static Layout computeLayout() {
        float x = PADDING_X;
        float y = PADDING_Y;
        float width = WINDOW_WIDTH - PADDING_X * 2;
        float height = WINDOW_HEIGHT - PADDING_Y * 2;

        float size = std::floor(height / 2);
        float gap = std::floor((width - 3 * size) / 4);
        float topY = y + gap;
        float bottomY = y + height - gap - size;
        float topHeight = bottomY - gap - topY;

        auto square = [&](int column) {
            return raylib::Rectangle(
                x + gap + column * (size + gap), bottomY, size, size
            );
        };

        return {
            {x, y, width, height},
            {x + gap, topY, gap, topHeight},
            {x + gap * 3, topY, width - gap * 6, topHeight},
            {x + width - gap * 2, topY, gap, topHeight},
            square(0),
            square(1),
            square(2),
            size / 3,
        };
    }

    static raylib::Vector2 centerOf(raylib::Rectangle rect) {
        return {rect.x + rect.width / 2, rect.y + rect.height / 2};
    }

    static float chordHalfLength(float offset) {
        return std::sqrt(std::fmax(0.0f, 1 - offset * offset));
    }

    raylib::Vector2 toScreen(raylib::Vector2 center, raylib::Vector2 point)
        const {
        return {
            center.x + point.x * layout.ballRadius,
            center.y - point.y * layout.ballRadius
        };
    }

    void selectPreviousClub() {
        int count = static_cast<int>(clubs.size());
        clubIndex = (clubIndex + count - 1) % count;
    }

    void selectNextClub() {
        clubIndex = (clubIndex + 1) % static_cast<int>(clubs.size());
    }

    void handleKeys() {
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
        if (IsKeyPressed(KEY_Q)) {
            selectPreviousClub();
        }
        if (IsKeyPressed(KEY_E)) {
            selectNextClub();
        }
    }

    void drawMarker(raylib::Vector2 center, raylib::Vector2 point, bool locked)
        const {
        raylib::Vector2 position = toScreen(center, point);
        float radius = picker.getPointRadius() * layout.ballRadius;
        ::DrawCircleV(position, radius, locked ? Theme::LOCKED : Theme::MARKER);
    }

    void drawHorizontalGuide(raylib::Vector2 center, float offset) const {
        float y = toScreen(center, {0, offset}).y;
        float half = chordHalfLength(offset) * layout.ballRadius;
        ::DrawLineEx(
            {center.x - half, y},
            {center.x + half, y},
            Theme::LINE_THICKNESS,
            Theme::GUIDE
        );
    }

    void drawVerticalGuide(raylib::Vector2 center, float offset) const {
        float x = toScreen(center, {offset, 0}).x;
        float half = chordHalfLength(offset) * layout.ballRadius;
        ::DrawLineEx(
            {x, center.y - half},
            {x, center.y + half},
            Theme::LINE_THICKNESS,
            Theme::GUIDE
        );
    }

    void drawSpinner(raylib::Vector2 center) const {
        // raylib angles run clockwise on screen, theta counter-clockwise
        float angle = -picker.getTheta() * RAD2DEG;
        float halfWidth = SPINNER_WIDTH * picker.getSizeScale() / 2;
        float start = angle - halfWidth;
        float end = angle + halfWidth;
        float inner = layout.ballRadius * SPINNER_INNER;
        float outer = layout.ballRadius * SPINNER_OUTER;
        raylib::Color color =
            picker.isSpinLocked() ? Theme::LOCKED : Theme::MARKER;

        ::DrawRing(center, inner, outer, 0, 360, RING_SEGMENTS, Theme::TRACK);
        ::DrawCircleSector(
            center, layout.ballRadius, start, end, 0, color.Fade(WEDGE_OPACITY)
        );
        ::DrawRing(center, inner, outer, start, end, 0, color);
    }

    void drawGauge(raylib::Rectangle box) const {
        const raylib::Texture &gauge = clubs[clubIndex].gauge;
        float maxWidth = box.width - GAUGE_INSET * 2;
        float maxHeight = box.height - Theme::MARGIN * 2;
        float scale =
            std::fmin(maxWidth / gauge.width, maxHeight / gauge.height);
        float width = gauge.width * scale;
        float height = gauge.height * scale;
        float x = box.x + (box.width - width) / 2;
        float y = box.y + (box.height - height) / 2;
        float fill = picker.getFill();

        ::DrawTexturePro(
            gauge,
            {0, 0, (float)gauge.width, (float)gauge.height},
            {x, y, width, height},
            {0, 0},
            0,
            Theme::GAUGE_EMPTY
        );
        ::DrawTexturePro(
            gauge,
            {0, 0, gauge.width * fill, (float)gauge.height},
            {x, y, width * fill, height},
            {0, 0},
            0,
            picker.isPowerLocked() ? Theme::LOCKED : Theme::GAUGE_FILLED
        );
        float edgeX = x + width * fill;
        ::DrawLineEx(
            {edgeX, y},
            {edgeX, y + height},
            Theme::LINE_THICKNESS,
            Theme::MARKER
        );
    }

    void drawClubButton(
        raylib::Rectangle box,
        const char *key,
        int direction,
        KeyboardKey keyCode
    ) const {
        bool pressed = IsKeyDown(keyCode);
        Widgets::drawBox(box);
        Widgets::drawKey(Widgets::keyBottomCenter(box), key, pressed);
        raylib::Vector2 arrowCenter = {
            box.x + box.width / 2,
            box.y + (box.height - Theme::KEY_SIZE - Theme::MARGIN) / 2
        };
        Widgets::drawArrow(arrowCenter, box.width / 2, direction, pressed);
    }

    void drawPowerBox(raylib::Rectangle box) const {
        bool locked = picker.isPowerLocked();
        Widgets::drawBox(box);
        Widgets::drawKey(Widgets::keyCorner(box), "W", locked);
        drawGauge(box);
        Widgets::drawTitle(box, clubs[clubIndex].name.c_str());
        int percent = (int)std::round(picker.getFill() * 100);
        Widgets::drawReadout(box, ::TextFormat("%d%%", percent));
    }

    void drawVerticalSpinBox(raylib::Rectangle box) const {
        bool locked = picker.isVerticalLocked();
        raylib::Vector2 center = centerOf(box);
        raylib::Vector2 point = {
            picker.getLockedPoint().x, picker.getVertical()
        };
        Widgets::drawBox(box);
        Widgets::drawKey(Widgets::keyCorner(box), "A", locked);
        sideView.draw(center, layout.ballRadius);
        drawHorizontalGuide(center, point.y);
        drawMarker(center, point, locked);
        Widgets::drawTitle(box, "Vertical Spin");
        Widgets::drawReadout(box, ::TextFormat("%+.2f", point.y));
    }

    void drawHorizontalSpinBox(raylib::Rectangle box) const {
        bool locked = picker.isHorizontalLocked();
        raylib::Vector2 center = centerOf(box);
        raylib::Vector2 point = {
            picker.getHorizontal(), picker.getLockedPoint().y
        };
        Widgets::drawBox(box);
        Widgets::drawKey(Widgets::keyCorner(box), "S", locked);
        sideView.draw(center, layout.ballRadius);
        drawVerticalGuide(center, point.x);
        drawMarker(center, point, locked);
        Widgets::drawTitle(box, "Horizontal Spin");
        Widgets::drawReadout(box, ::TextFormat("%+.2f", point.x));
    }

    void drawAngleBox(raylib::Rectangle box) const {
        bool locked = picker.isSpinLocked();
        raylib::Vector2 center = centerOf(box);
        int degrees = (int)std::floor(picker.getTheta() * RAD2DEG);
        Widgets::drawBox(box);
        Widgets::drawKey(Widgets::keyCorner(box), "D", locked);
        topView.draw(center, layout.ballRadius);
        drawSpinner(center);
        Widgets::drawTitle(box, "Angle");
        Widgets::drawReadout(box, ::TextFormat("%d deg", degrees));
    }

  public:
    static constexpr float SPINNER_WIDTH = 20.0f; // degrees
    static constexpr float SPINNER_INNER = 1.05f;
    static constexpr float SPINNER_OUTER = 1.15f;
    static constexpr int RING_SEGMENTS = 64;
    static constexpr float WEDGE_OPACITY = 0.35f;
    static constexpr float GAUGE_INSET = 65.0f;

    GUI()
        : sideView("/textures/ball-2d.png", {128.0f, 128.0f}, 101.5f),
          topView("/textures/ball-2d-over.png", {128.0f, 128.0f}, 101.5f),
          layout(computeLayout()) {
        clubs.emplace_back(Stroke::DRIVER, "Driver", "/textures/Driver.png");
        clubs.emplace_back(Stroke::IRON, "Iron", "/textures/Iron.png");
        clubs.emplace_back(Stroke::WEDGE, "Wedge", "/textures/Wedge.png");
        clubs.emplace_back(Stroke::PUTTER, "Putter", "/textures/Putter.png");
    }

    const Club &getClub() const {
        return clubs[clubIndex];
    }

    void listen(double dt, Game &game, Controller &controller) {
        if (IsKeyPressed(KEY_TAB)) {
            if (picker.done()) {
                game.stroke.set(
                    getClub().type,
                    picker.getVertical(),
                    picker.getHorizontal(),
                    picker.getTheta(),
                    picker.getFill()
                );
                picker.reset();
                controller.setEnabled(true);
                enabled = false;
            } else {
                controller.toggle();
                enabled = !enabled;
            }
        }

        if (!enabled) {
            return;
        }

        handleKeys();
        picker.update(dt);
    }

    void draw(const Game &game) {
        if (!enabled) {
            return;
        }

        Widgets::drawPanel(layout.panel);
        drawClubButton(layout.previousClub, "Q", -1, KEY_Q);
        drawPowerBox(layout.power);
        drawClubButton(layout.nextClub, "E", 1, KEY_E);
        drawVerticalSpinBox(layout.verticalSpin);
        drawHorizontalSpinBox(layout.horizontalSpin);
        drawAngleBox(layout.angle);
    }
};
