#pragma once
// Full-screen toggleable Frontier World Map (Tab).
// Shows Wendmere, River Wend, bridge, ford, Wend Mill, Greyneedle Ridge,
// The Hollow Gate, live player marker, and current objective pin.

#include "art/Palette.hpp"
#include "game/Campaign.hpp"
#include "world/MapData.hpp"

namespace hg {

struct WorldMapUI {
    bool open = false;

    void draw(Vector2 heroPos, const CampaignState& camp) const {
        if (!open) return;
        DrawRectangle(0, 0, W, H, {12, 11, 18, 250});

        const int mx = 40, my = 28, mw = 400, mh = 212;
        DrawRectangle(mx, my, mw, mh, {0x20, 0x2d, 0x26, 255});
        DrawRectangleLines(mx - 1, my - 1, mw + 2, mh + 2, pal::uiGoldLt);

        auto toMap = [&](float wx, float wy) -> Vector2 {
            return {mx + (wx / float(MAP_W)) * mw, my + (wy / float(MAP_H)) * mh};
        };

        // Paint coarse terrain from FRONTIER_TILES
        for (int ty = 0; ty < MAP_TILES_H; ++ty) {
            for (int tx = 0; tx < MAP_TILES_W; ++tx) {
                char ch = FRONTIER_TILES[ty][tx];
                Color c = pal::grassDk;
                if (ch == '=') c = pal::dirtA;
                else if (ch == 'c') c = pal::stoneB;
                else if (ch == '~') c = (ty == 58 || ty == 59 || ty == 79 || ty == 80) ? pal::woodLight : pal::waterB;
                else if (ch == '#') c = pal::stoneDk;
                else if (ch == 'T') c = pal::leafDeep;
                else if (ch == ',') c = pal::leafMid;
                else continue;

                int px = mx + (tx * mw) / MAP_TILES_W;
                int py = my + (ty * mh) / MAP_TILES_H;
                DrawRectangle(px, py, 3, 3, c);
            }
        }

        // Landmarks
        auto pin = [&](float wx, float wy, Color col, const char* lbl, bool alignLeft = false) {
            Vector2 p = toMap(wx, wy);
            DrawCircle(int(p.x), int(p.y), 3.0f, pal::outline);
            DrawCircle(int(p.x), int(p.y), 2.0f, col);
            int lx = alignLeft ? (int(p.x) - MeasureText(lbl, 8) - 5) : (int(p.x) + 5);
            DrawText(lbl, lx, int(p.y) - 4, 8, pal::bone);
        };

        pin(664.0f, 768.0f, pal::amber, "Wendmere (Inn)");
        pin(1468.0f, 1384.0f, camp.millRestored ? pal::jade : pal::rust,
            camp.millRestored ? "Wend Mill (Running)" : "Wend Mill (Jammed)");
        pin(1780.0f, 376.0f, pal::gold, "Greyneedle Ridge", true);
        pin(1382.0f, 200.0f, camp.sluiceOpened ? pal::jade : pal::frost, "Upstream Sluice");
        pin(2400.0f, 898.0f, pal::violet, "Hollow Gate", true);

        // Player position pulsing marker
        Vector2 hp = toMap(heroPos.x, heroPos.y);
        DrawCircleLines(int(hp.x), int(hp.y), 5.0f, pal::gold);
        DrawCircle(int(hp.x), int(hp.y), 2.5f, pal::bone);

        DrawText("THE FRONTIER OF WENDMERE", mx, 10, 14, pal::gold);
        DrawText(camp.activeGoalText().c_str(), mx, my + mh + 7, 10, pal::jade);
        DrawText("TAB / Esc: Close Map", mx + mw - 110, 12, 10, pal::boneDim);
    }
};

} // namespace hg
