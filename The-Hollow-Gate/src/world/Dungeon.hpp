#pragma once
// Three handcrafted dungeon floors:
// Floor 1: Forgotten Ruins (torchlit watch post with cover pillars)
// Floor 2: The Hollow Depths (narrow vaulted corridors + Royal Maintenance Passage payoff)
// Floor 3: The Sealed Chamber (cold crystals feeding the Royal Gate Machine + Warden arena)

#include "art/Palette.hpp"
#include "core/Types.hpp"

namespace hg {

struct DungeonFloor {
    int floor = 1; // 1..3
    int w = 640, h = 480;
    std::vector<Rectangle> walls;
    std::vector<Rectangle> pillars; // cover against archers & line-of-sight blockers
    std::vector<Vector2> torches;
    std::vector<Vector2> crystals;
    Vector2 spawnPos{};
    Vector2 exitPortal{};
    Vector2 secretDoor{};
    Rectangle secretGateWall{};
    Vector2 secretChest{};
    bool secretChestLooted = false;
    Vector2 bossEngine{};
    bool shortcutOpen = false;
    bool cleared = false;

    const char* name() const {
        if (floor == 1) return "FLOOR 1 - Forgotten Ruins";
        if (floor == 2) return "FLOOR 2 - The Hollow Depths";
        return "FLOOR 3 - The Sealed Chamber";
    }

    const char* subtitle() const {
        if (floor == 1) return "Torchlit former watch post. Watch for shields and sightlines.";
        if (floor == 2) return "Royal survey sigils line the stone. Why did the crown dig here?";
        return "Cold crystals feed a royal machine bearing your exile crest.";
    }

    void build(int floorNum, bool surveyRead) {
        floor = std::clamp(floorNum, 1, 3);
        walls.clear();
        pillars.clear();
        torches.clear();
        crystals.clear();
        secretChestLooted = false;
        shortcutOpen = false;
        cleared = false;
        secretGateWall = {0, 0, 0, 0};

        if (floor == 1) {
            w = 640; h = 480;
            spawnPos = {72.0f, 240.0f};
            exitPortal = {584.0f, 240.0f};
            // Outer walls
            walls.push_back({0, 0, 640, 28});
            walls.push_back({0, 452, 640, 28});
            walls.push_back({0, 0, 28, 480});
            walls.push_back({612, 0, 28, 480});
            // Ruined watch post dividing walls with archways
            walls.push_back({200, 28, 24, 150});
            walls.push_back({200, 302, 24, 150});
            walls.push_back({410, 28, 24, 130});
            walls.push_back({410, 322, 24, 130});
            // Cover pillars (block archer shots!)
            pillars = {
                {130, 175, 24, 24}, {130, 280, 24, 24},
                {300, 160, 24, 24}, {300, 296, 24, 24},
                {485, 170, 24, 24}, {485, 286, 24, 24}
            };
            torches = {
                {64, 140}, {64, 340}, {226, 176}, {226, 304},
                {436, 156}, {436, 324}, {580, 180}, {580, 300}
            };
        } else if (floor == 2) {
            w = 680; h = 500;
            spawnPos = {64.0f, 250.0f};
            exitPortal = {620.0f, 250.0f};
            walls.push_back({0, 0, 680, 28});
            walls.push_back({0, 472, 680, 28});
            walls.push_back({0, 0, 28, 500});
            walls.push_back({652, 0, 28, 500});
            // Narrow vaulted corridors + northern Royal Maintenance Passage
            walls.push_back({160, 120, 26, 260}); // separates west hall & center
            walls.push_back({340, 28, 26, 170});
            walls.push_back({340, 290, 26, 182});
            walls.push_back({186, 120, 154, 24}); // ceiling of south/center split
            // Maintenance passage gate at (248, 86) - unlocked if surveyRead!
            secretDoor = {210.0f, 74.0f};
            secretGateWall = {245.0f, 28.0f, 18.0f, 92.0f};
            shortcutOpen = surveyRead;
            secretChest = {295.0f, 68.0f};
            pillars = {{100, 180, 22, 22}, {100, 300, 22, 22}, {455, 190, 24, 24}, {455, 290, 24, 24}};
            torches = {{54, 180}, {54, 320}, {260, 240}, {380, 180}, {380, 320}};
            crystals = {{295, 48}, {540, 90}, {540, 410}, {610, 190}, {610, 310}};
        } else {
            w = 640; h = 500;
            spawnPos = {74.0f, 250.0f};
            exitPortal = {578.0f, 250.0f};
            bossEngine = {420.0f, 250.0f};
            walls.push_back({0, 0, 640, 28});
            walls.push_back({0, 472, 640, 28});
            walls.push_back({0, 0, 28, 500});
            walls.push_back({612, 0, 28, 500});
            // Corner buttresses & sanctuary pillars
            pillars = {
                {220, 120, 26, 26}, {220, 354, 26, 26},
                {480, 120, 26, 26}, {480, 354, 26, 26}
            };
            crystals = {
                {160, 70}, {160, 430}, {330, 80}, {330, 420},
                {520, 70}, {520, 430}, {420, 145}, {420, 355}
            };
        }
    }

    int gridW() const { return w / NAV_CELL; }
    int gridH() const { return h / NAV_CELL; }
    bool inBoundsCell(int cx, int cy) const { return cx >= 0 && cy >= 0 && cx < gridW() && cy < gridH(); }
    bool isSolidCell(int cx, int cy) const {
        if (!inBoundsCell(cx, cy)) return true;
        return circleBlocked({cx * NAV_CELL + 4.0f, cy * NAV_CELL + 4.0f}, 3.6f);
    }

    bool circleBlocked(Vector2 p, float r) const {
        if (p.x - r < 28.0f || p.y - r < 28.0f || p.x + r > w - 28.0f || p.y + r > h - 28.0f) return true;
        for (const auto& wall : walls) if (CheckCollisionCircleRec(p, r, wall)) return true;
        for (const auto& pil : pillars) if (CheckCollisionCircleRec(p, r, pil)) return true;
        if (floor == 2 && !shortcutOpen && secretGateWall.width > 0.0f) {
            if (CheckCollisionCircleRec(p, r, secretGateWall)) return true;
        }
        return false;
    }

    Vector2 moveWithSlide(Vector2 pos, Vector2 delta, float r) const {
        Vector2 out = pos;
        if (std::abs(delta.x) > 1e-5f) {
            Vector2 cand{out.x + delta.x, out.y};
            if (!circleBlocked(cand, r)) out.x = cand.x;
        }
        if (std::abs(delta.y) > 1e-5f) {
            Vector2 cand{out.x, out.y + delta.y};
            if (!circleBlocked(cand, r)) out.y = cand.y;
        }
        return out;
    }

    bool lineClear(Vector2 a, Vector2 b) const {
        float d = dist(a, b);
        int steps = std::max(1, int(std::ceil(d / 6.0f)));
        for (int i = 1; i < steps; ++i) {
            float t = float(i) / float(steps);
            if (circleBlocked({a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t}, 2.0f)) return false;
        }
        return true;
    }

    void drawFloor(float time) const {
        Color bg = (floor == 1) ? Color{0x24, 0x22, 0x2b, 255}
                 : (floor == 2) ? Color{0x1b, 0x1e, 0x29, 255}
                                : Color{0x15, 0x18, 0x26, 255};
        ClearBackground(bg);

        // Textured stone slab floor
        for (int ty = 28; ty < h - 28; ty += 16) {
            for (int tx = 28; tx < w - 28; tx += 16) {
                uint32_t hsh = hash2d(tx / 16, ty / 16, uint32_t(floor * 131));
                Color tileCol = (hsh % 4 == 0) ? ColorBrightness(bg, 0.14f)
                              : (hsh % 5 == 0) ? ColorBrightness(bg, -0.12f) : bg;
                DrawRectangle(tx, ty, 15, 15, tileCol);
                if (floor >= 2 && (hsh % 17 == 0)) {
                    // Royal survey floor inlays
                    DrawRectangleLines(tx + 3, ty + 3, 9, 9, Fade(floor == 3 ? pal::frost : pal::gold, 0.22f));
                }
            }
        }

        // Walls & stone borders
        for (const auto& r : walls) {
            DrawRectangleRec(r, pal::stoneDk);
            DrawRectangle(int(r.x), int(r.y), int(r.width), 4, pal::stoneB);
            DrawRectangleLinesEx(r, 1.0f, pal::outline);
        }
        for (const auto& r : pillars) {
            DrawRectangle(int(r.x) - 2, int(r.y) + int(r.height) - 3, int(r.width) + 4, 6, {12, 10, 18, 120});
            DrawRectangle(int(r.x), int(r.y) - 10, int(r.width), int(r.height) + 10, pal::stoneA);
            DrawRectangle(int(r.x), int(r.y) - 10, int(r.width), 6, pal::stoneHi);
            DrawRectangleLines(int(r.x), int(r.y) - 10, int(r.width), int(r.height) + 10, pal::outline);
        }

        // Floor 2 secret Royal Maintenance gate & chest
        if (floor == 2) {
            if (!shortcutOpen && secretGateWall.width > 0.0f) {
                DrawRectangleRec(secretGateWall, pal::iron);
                DrawRectangleLinesEx(secretGateWall, 1.0f, pal::gold);
            }
            if (!secretChestLooted) {
                int cx = int(secretChest.x), cy = int(secretChest.y);
                DrawRectangle(cx - 8, cy - 8, 16, 12, pal::outline);
                DrawRectangle(cx - 7, cy - 7, 14, 10, pal::woodMid);
                DrawRectangle(cx - 7, cy - 3, 14, 2, pal::gold);
            }
        }

        // Torches
        for (Vector2 tp : torches) {
            int x = int(tp.x), y = int(tp.y);
            DrawRectangle(x - 2, y - 8, 4, 8, pal::woodDark);
            float f = 0.85f + 0.15f * std::sin(time * 9.0f + tp.x);
            DrawCircle(x, y - 9, 3.0f * f, pal::amber);
            BeginBlendMode(BLEND_ADDITIVE);
            DrawCircleGradient({float(x), float(y - 6)}, 38.0f * f, {255, 145, 55, 42}, {255, 145, 55, 0});
            EndBlendMode();
        }

        // Cold cyan crystals (Floors 2 & 3)
        for (Vector2 cp : crystals) {
            int x = int(cp.x), y = int(cp.y);
            DrawTriangle({float(x), float(y - 16)}, {float(x - 6), float(y + 2)}, {float(x + 6), float(y + 2)}, pal::frostDk);
            DrawTriangle({float(x), float(y - 14)}, {float(x - 3), float(y)}, {float(x + 2), float(y)}, pal::frost);
            if (floor == 3) {
                // Energy conduit line feeding central Royal Gate Machine
                DrawLineEx({float(x), float(y - 4)}, {bossEngine.x, bossEngine.y - 12}, 1.0f, Fade(pal::frost, 0.25f));
            }
            BeginBlendMode(BLEND_ADDITIVE);
            DrawCircleGradient({float(x), float(y - 6)}, 28.0f, {100, 210, 245, 36}, {100, 210, 245, 0});
            EndBlendMode();
        }

        // Floor 3 Royal Gate Engine (bears the same royal crest!)
        if (floor == 3) {
            int ex = int(bossEngine.x), ey = int(bossEngine.y);
            DrawEllipse(ex, ey + 6, 32, 10, {12, 10, 20, 140});
            DrawRectangle(ex - 26, ey - 32, 52, 36, pal::stoneDk);
            DrawRectangle(ex - 24, ey - 30, 48, 32, pal::iron);
            DrawRectangleLines(ex - 26, ey - 32, 52, 36, pal::gold);
            // Glowing rift core + golden royal crest
            float p = 0.5f + 0.5f * std::sin(time * 3.5f);
            DrawCircle(ex, ey - 14, 10.0f + 2.0f * p, pal::frostDk);
            DrawCircle(ex, ey - 14, 6.0f + p, pal::frost);
            DrawRectangle(ex - 5, ey - 28, 10, 7, pal::gold);
            DrawRectangle(ex - 3, ey - 26, 6, 3, pal::uiInk);
        }

        // Return / Exit portal at spawn (back to village) and exit (next floor when cleared)
        DrawEllipse(int(spawnPos.x), int(spawnPos.y) - 6, 12, 16, Fade(pal::jade, 0.45f));
        DrawEllipse(int(spawnPos.x), int(spawnPos.y) - 6, 7, 11, pal::jade);

        if (cleared && floor < 3) {
            float p = 0.5f + 0.5f * std::sin(time * 4.0f);
            DrawEllipse(int(exitPortal.x), int(exitPortal.y) - 8, 14, 20, Fade(pal::violet, 0.5f + 0.3f * p));
            DrawEllipse(int(exitPortal.x), int(exitPortal.y) - 8, 8, 14, pal::frost);
        }
    }
};

} // namespace hg
