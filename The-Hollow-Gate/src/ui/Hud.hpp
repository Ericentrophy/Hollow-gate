#pragma once
// Ornate dark-gold ARPG HUD inspired by the reference screenshots:
// - Bottom-left diamond flask slot + angled HP/XP frame
// - Bottom-right diamond skill bar (Cleave, Fireball, Frost Nova, Dodge)
// - Top-right compact corner minimap & active objective tracker
// - Top-center Boss health bar when fighting a Boss

#include "art/Palette.hpp"
#include "game/Build.hpp"
#include "game/Campaign.hpp"
#include "game/Combat.hpp"
#include "world/MapData.hpp"

namespace hg {

inline void drawDiamond(int cx, int cy, int r, Color fill, Color border) {
    Vector2 t{float(cx), float(cy - r)}, rt{float(cx + r), float(cy)}, b{float(cx), float(cy + r)}, l{float(cx - r), float(cy)};
    DrawTriangle(t, l, rt, fill);
    DrawTriangle(l, b, rt, fill);
    DrawLineEx(t, rt, 1.0f, border);
    DrawLineEx(rt, b, 1.0f, border);
    DrawLineEx(b, l, 1.0f, border);
    DrawLineEx(l, t, 1.0f, border);
}

struct HudState {
    std::string currentRegion;
    std::string bannerText;
    float bannerTimer = 0.0f;
    static constexpr float BANNER_DURATION = 3.0f;

    std::string toastText;
    float toastTimer = 0.0f;

    void notify(std::string msg, float dur = 2.8f) {
        toastText = std::move(msg);
        toastTimer = dur;
    }

    void updateRegion(const char* region, float dt) {
        if (currentRegion != region) {
            currentRegion = region;
            bannerText = region;
            bannerTimer = BANNER_DURATION;
        }
        bannerTimer = std::max(0.0f, bannerTimer - dt);
        toastTimer = std::max(0.0f, toastTimer - dt);
    }

    void drawSkillGlyph(int cx, int cy, int skillIdx, const CastProfile& cast) const {
        if (skillIdx == 0) {
            // Cleave sword arc
            DrawLine(cx - 5, cy + 4, cx + 5, cy - 5, pal::bone);
            DrawLine(cx - 3, cy + 5, cx + 6, cy - 4, cast.fire ? pal::amberGlow : pal::gold);
        } else if (skillIdx == 1) {
            // Fireball flame
            DrawCircle(cx, cy, 4, pal::amberGlow);
            DrawCircle(cx - 1, cy - 1, 2, pal::amber);
            if (cast.multiProj && cast.skill == 1) {
                DrawPixel(cx - 5, cy - 3, pal::amber);
                DrawPixel(cx + 5, cy + 3, pal::amber);
            }
        } else {
            // Frost Nova star
            DrawLine(cx - 5, cy, cx + 5, cy, pal::frost);
            DrawLine(cx, cy - 5, cx, cy + 5, pal::frost);
            DrawPixel(cx - 3, cy - 3, pal::bone);
            DrawPixel(cx + 3, cy + 3, pal::bone);
        }
    }

    void draw(const PlayerStats& p, const BuildSystem& build, const CastProfile& cast,
              const CampaignState& camp, const CombatWorld& combat, Vector2 heroPos,
              bool inDungeon, float attackCd, float dodgeCd, bool muted, bool debugMode) const {
        // 1. Top-left region banner
        if (bannerTimer > 0.0f && !bannerText.empty()) {
            float alpha = 1.0f;
            if (bannerTimer > BANNER_DURATION - 0.35f) alpha = (BANNER_DURATION - bannerTimer) / 0.35f;
            else if (bannerTimer < 0.65f) alpha = bannerTimer / 0.65f;
            uint8_t a = uint8_t(255.0f * std::clamp(alpha, 0.0f, 1.0f));
            int tw = MeasureText(bannerText.c_str(), 10);
            DrawRectangle(8, 8, tw + 14, 16, {pal::uiInk.r, pal::uiInk.g, pal::uiInk.b, uint8_t((215 * a) / 255)});
            DrawRectangle(8, 8, 2, 16, {pal::gold.r, pal::gold.g, pal::gold.b, a});
            DrawText(bannerText.c_str(), 15, 11, 10, {pal::bone.r, pal::bone.g, pal::bone.b, a});
        }

        // 2. Top-center Boss Health Bar
        for (const auto& e : combat.enemies) {
            if (!e.isBoss || dist(e.pos, heroPos) > 220.0f) continue;
            int bw = 200, bx = (W - bw) / 2, by = 10;
            DrawRectangle(bx - 2, by - 2, bw + 4, 18, pal::uiInk);
            DrawRectangleLines(bx - 2, by - 2, bw + 4, 18, pal::uiBorder);
            int tw = MeasureText(e.bossName.c_str(), 10);
            DrawText(e.bossName.c_str(), (W - tw) / 2, by, 10, pal::gold);
            DrawRectangle(bx, by + 11, bw, 4, {0x2b, 0x15, 0x1a, 255});
            DrawRectangle(bx, by + 11, bw * std::max(0, e.hp) / std::max(1, e.maxHp), 4, pal::crimson);
            break;
        }

        // 3. Top-right Corner Minimap (explore) & compact Quest Objective
        if (!inDungeon) {
            const int mw = 72, mh = 45;
            const int mx = W - mw - 8, my = 8;
            DrawRectangle(mx - 1, my - 1, mw + 2, mh + 2, pal::uiInk);
            DrawRectangleLines(mx - 1, my - 1, mw + 2, mh + 2, pal::uiBorder);
            // Tiny map silhouette
            DrawRectangle(mx, my, mw, mh, {0x22, 0x32, 0x29, 255});
            DrawRectangle(mx + (82 * mw) / 160, my, 4, mh, pal::waterA); // River Wend
            DrawRectangle(mx + (32 * mw) / 160, my + (44 * mh) / 100, 12, 7, pal::stoneA); // Wendmere
            DrawRectangle(mx + (54 * mw) / 160, my + (48 * mh) / 100, 32, 3, pal::dirtA); // East road
            DrawRectangle(mx + (90 * mw) / 160, my + (84 * mh) / 100, 5, 5, camp.millRestored ? pal::jade : pal::amber);
            DrawRectangle(mx + (148 * mw) / 160, my + (54 * mh) / 100, 5, 5, pal::violet);
            // Hero dot
            int hx = mx + std::clamp(int((heroPos.x / MAP_W) * mw), 1, mw - 2);
            int hy = my + std::clamp(int((heroPos.y / MAP_H) * mh), 1, mh - 2);
            DrawRectangle(hx - 1, hy - 1, 3, 3, pal::bone);
            DrawText("TAB Map", mx + 2, my + mh + 3, 8, pal::boneDim);
        }

        // 4. Bottom-left Ornate ARPG Frame (Flask diamond + HP bar + XP bar + Lv/Coins)
        {
            const int fx = 20, fy = H - 22;
            DrawRectangle(32, H - 32, 102, 26, pal::uiInk);
            DrawRectangleLines(32, H - 32, 102, 26, pal::uiBorder);
            // HP bar
            DrawRectangle(36, H - 28, 94, 7, {0x2b, 0x16, 0x1b, 255});
            int hpW = (94 * std::clamp(p.hp, 0, p.maxHp)) / std::max(1, p.maxHp);
            DrawRectangle(36, H - 28, hpW, 7, pal::crimson);
            DrawRectangle(36, H - 28, hpW, 2, pal::amberGlow);
            DrawText(TextFormat("%d/%d", p.hp, p.maxHp), 38, H - 29, 8, pal::bone);
            // XP bar
            DrawRectangle(36, H - 19, 94, 3, pal::outline);
            int xpW = (94 * std::clamp(p.exp, 0, p.level * 12)) / std::max(1, p.level * 12);
            DrawRectangle(36, H - 19, xpW, 3, pal::gold);
            DrawText(TextFormat("Lv%d  %dg  %dm", p.level, p.coins, p.materials), 36, H - 14, 8, pal::boneDim);

            // Diamond Flask Slot (Q)
            drawDiamond(fx, fy, 12, pal::uiPanel, pal::gold);
            DrawRectangle(fx - 3, fy - 4, 6, 8, p.flasks > 0 ? pal::crimson : pal::stoneDk);
            DrawRectangle(fx - 2, fy - 6, 4, 2, pal::boneDim);
            DrawText(TextFormat("Q:%d", p.flasks), fx - 8, fy + 9, 8, pal::bone);
        }

        // 5. Bottom-right Ornate Diamond Skill Hotbar (1:Cleave, 2:Fireball, 3:Frost, Shift:Dodge)
        {
            static constexpr const char* keys[4] = {"1", "2", "3", "SH"};
            for (int i = 0; i < 4; ++i) {
                int cx = W - 96 + i * 24;
                int cy = H - 24;
                bool active = (i < 3 && build.chosenSkill == i);
                bool onCd = (i == 3 && dodgeCd > 0.0f) || (i < 3 && active && attackCd > 0.0f);
                drawDiamond(cx, cy, 11, active ? Color{0x2f, 0x25, 0x3b, 245} : pal::uiInk,
                            active ? pal::uiGoldLt : pal::uiBorder);
                if (i < 3) {
                    drawSkillGlyph(cx, cy, i, cast);
                } else {
                    DrawLine(cx - 4, cy + 3, cx + 4, cy - 3, onCd ? pal::stoneDk : pal::jade);
                    DrawCircle(cx + 3, cy - 2, 2, onCd ? pal::stoneDk : pal::bone);
                }
                if (onCd) drawDiamond(cx, cy, 9, {10, 10, 16, 140}, {0, 0, 0, 0});
                DrawText(keys[i], cx - 3, cy + 12, 8, active ? pal::gold : pal::boneDim);
            }
            DrawText("I:Pack  J:Quest", W - 96, H - 45, 8, pal::boneDim);
        }

        // 6. Active toast notification
        if (toastTimer > 0.0f && !toastText.empty()) {
            int tw = MeasureText(toastText.c_str(), 10);
            int bx = (W - tw) / 2 - 8;
            DrawRectangle(bx, H - 62, tw + 16, 16, pal::uiInk);
            DrawRectangleLines(bx, H - 62, tw + 16, 16, pal::gold);
            DrawText(toastText.c_str(), bx + 8, H - 59, 10, pal::amber);
        }

        if (muted) DrawText("MUTED (M)", 8, 28, 8, pal::boneDim);
        if (debugMode) DrawText("F3 DEBUG", 8, 38, 8, pal::jade);
        (void)camp;
    }
};

} // namespace hg
