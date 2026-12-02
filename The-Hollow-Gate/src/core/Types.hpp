#pragma once
// Core constants, math helpers, and shared game enums for The Hollow Gate.
// 480x270 virtual canvas, 16px logical tile grid, 8px nav/collision grid.

#include <raylib.h>
#include <raymath.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace hg {

inline constexpr int W = 480;
inline constexpr int H = 270;
inline constexpr int TILE = 16;
inline constexpr int NAV_CELL = 8;
inline constexpr int MAP_TILES_W = 160;
inline constexpr int MAP_TILES_H = 100;
inline constexpr int MAP_W = MAP_TILES_W * TILE; // 2560
inline constexpr int MAP_H = MAP_TILES_H * TILE; // 1600
inline constexpr int NAV_W = MAP_W / NAV_CELL;   // 320
inline constexpr int NAV_H = MAP_H / NAV_CELL;   // 200
inline constexpr float FIXED_DT = 1.0f / 60.0f;

enum class Dir : int { S = 0, N = 1, E = 2, W = 3 };
enum class GameState { Intro, Explore, Dungeon, Ending };

inline float distSq(Vector2 a, Vector2 b) {
    float dx = a.x - b.x, dy = a.y - b.y;
    return dx * dx + dy * dy;
}

inline float dist(Vector2 a, Vector2 b) {
    return std::sqrt(distSq(a, b));
}

inline bool nearPt(Vector2 a, Vector2 b, float r) {
    return distSq(a, b) <= r * r;
}

inline Vector2 vecNorm(Vector2 v) {
    float l2 = v.x * v.x + v.y * v.y;
    if (l2 < 1e-6f) return {0.0f, 0.0f};
    float inv = 1.0f / std::sqrt(l2);
    return {v.x * inv, v.y * inv};
}

inline uint32_t hash2d(int x, int y, uint32_t seed = 0x9E3779B9u) {
    uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + seed * 1442695041u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

inline float valueNoise(float x, float y, uint32_t seed = 42) {
    int ix = int(std::floor(x));
    int iy = int(std::floor(y));
    float fx = x - ix;
    float fy = y - iy;
    float ux = fx * fx * (3.0f - 2.0f * fx);
    float uy = fy * fy * (3.0f - 2.0f * fy);
    auto rnd = [&](int gx, int gy) {
        return float(hash2d(gx, gy, seed) & 1023u) / 1023.0f;
    };
    float a = rnd(ix, iy);
    float b = rnd(ix + 1, iy);
    float c = rnd(ix, iy + 1);
    float d = rnd(ix + 1, iy + 1);
    return a + (b - a) * ux + (c - a) * uy + (a - b - c + d) * ux * uy;
}

inline float fbmNoise(float x, float y, uint32_t seed = 42) {
    float v = 0.0f;
    float amp = 0.5f;
    float freq = 1.0f;
    for (int i = 0; i < 3; ++i) {
        v += amp * valueNoise(x * freq, y * freq, seed + uint32_t(i * 97));
        freq *= 2.05f;
        amp *= 0.5f;
    }
    return v;
}

inline Rectangle computeDstRect(int sw, int sh) {
    int s = std::max(1, std::min(sw / W, sh / H));
    float dw = float(W * s), dh = float(H * s);
    return {float((sw - W * s) / 2), float((sh - H * s) / 2), dw, dh};
}

inline int computeScale(int sw, int sh) {
    return std::max(1, std::min(sw / W, sh / H));
}

} // namespace hg
