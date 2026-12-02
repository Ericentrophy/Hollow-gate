#pragma once
// Elevated 3/4 ARPG camera with critically damped directional look-ahead,
// integer snapping, and combat trauma screen shake.

#include "core/Types.hpp"

namespace hg {

struct GameCamera {
    static constexpr float LEAD_MAX_X = 48.0f;
    static constexpr float LEAD_MAX_Y = 28.0f;
    static constexpr float SMOOTH_TIME = 0.35f;

    Vector2 lead{0.0f, 0.0f};
    Vector2 leadVel{0.0f, 0.0f};
    Vector2 topLeft{0.0f, 0.0f};
    float trauma = 0.0f;
    float shakeClock = 0.0f;
    float clampW = float(MAP_W);
    float clampH = float(MAP_H);

    void setBounds(float mapW, float mapH) {
        clampW = mapW;
        clampH = mapH;
    }

    void addTrauma(float amount) {
        trauma = std::min(1.0f, trauma + amount);
    }

    void snapTo(Vector2 heroPos) {
        lead = {0.0f, 0.0f};
        leadVel = {0.0f, 0.0f};
        trauma = 0.0f;
        updateTopLeft(heroPos);
    }

    void update(Vector2 heroPos, Vector2 moveDir, float dt) {
        shakeClock += dt;
        trauma = std::max(0.0f, trauma - 2.2f * dt);

        Vector2 target{moveDir.x * LEAD_MAX_X, moveDir.y * LEAD_MAX_Y};
        float omega = 2.0f / SMOOTH_TIME;
        float x = omega * dt;
        float expTerm = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);

        for (int axis = 0; axis < 2; ++axis) {
            float cur = (axis == 0) ? lead.x : lead.y;
            float tgt = (axis == 0) ? target.x : target.y;
            float vel = (axis == 0) ? leadVel.x : leadVel.y;
            float delta = cur - tgt;
            float temp = (vel + omega * delta) * dt;
            float newVel = (vel - omega * temp) * expTerm;
            float newVal = tgt + (delta + temp) * expTerm;
            if (axis == 0) { lead.x = newVal; leadVel.x = newVel; }
            else { lead.y = newVal; leadVel.y = newVel; }
        }
        updateTopLeft(heroPos);
    }

    void updateTopLeft(Vector2 heroPos) {
        float shakeSq = trauma * trauma;
        float sx = std::round(4.0f * shakeSq * std::sin(shakeClock * 89.0f));
        float sy = std::round(3.0f * shakeSq * std::sin(shakeClock * 117.0f));
        float cx = std::round(heroPos.x) + std::round(lead.x) - float(W / 2);
        float cy = std::round(heroPos.y) + std::round(lead.y) - float(H / 2);
        topLeft.x = std::clamp(cx, 0.0f, std::max(0.0f, clampW - W)) + sx;
        topLeft.y = std::clamp(cy, 0.0f, std::max(0.0f, clampH - H)) + sy;
    }

    Camera2D raylibCam() const { return {{0.0f, 0.0f}, topLeft, 0.0f, 1.0f}; }
    Rectangle viewRect() const { return {topLeft.x, topLeft.y, float(W), float(H)}; }
    Vector2 virtToWorld(Vector2 virt) const { return {virt.x + topLeft.x, virt.y + topLeft.y}; }
    Vector2 worldToVirt(Vector2 world) const { return {world.x - topLeft.x, world.y - topLeft.y}; }
};

} // namespace hg
