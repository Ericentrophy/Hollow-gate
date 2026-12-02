#pragma once
// Named NPC sprites and interaction data for Wendmere and Wend Mill.
// Each character has a distinct silhouette, apron/cloak/apron color, and role.

#include "art/Palette.hpp"
#include "core/Types.hpp"

namespace hg {

enum class NpcRoleId {
    Odile = 0,   // Innkeeper
    Hilda = 1,   // Baker
    Garrick = 2, // Blacksmith
    Cora = 3,    // Merchant
    Vespera = 4, // Alchemist
    Thorne = 5,  // Guild Captain
    Aldous = 6,  // Mayor
    Tobias = 7   // Miller
};

struct Npc {
    NpcRoleId roleId = NpcRoleId::Odile;
    std::string name;
    std::string role;
    Vector2 pos{};
    std::vector<std::string> lines;
    float interactRadius = 24.0f;

    void draw(float time) const {
        int x = int(std::round(pos.x));
        int y = int(std::round(pos.y));
        int sway = (std::sin(time * 2.4f + pos.x * 0.1f) > 0.35f) ? -1 : 0;

        DrawEllipse(x, y, 6, 2, {16, 12, 22, 110});

        Color coat = pal::woodMid;
        Color accent = pal::plaster;
        Color hair = pal::hair;
        bool bun = false;
        bool apron = false;
        bool lantern = false;
        bool armor = false;

        switch (roleId) {
            case NpcRoleId::Odile:   coat = {0x9e, 0x62, 0x45, 255}; accent = {0x4d, 0x73, 0x58, 255}; hair = {0x8e, 0x8c, 0x92, 255}; bun = true; apron = true; lantern = true; break;
            case NpcRoleId::Hilda:   coat = {0x85, 0x4a, 0x3b, 255}; accent = pal::plasterHi; hair = pal::woodLight; bun = true; apron = true; break;
            case NpcRoleId::Garrick: coat = pal::stoneDk; accent = pal::woodDark; hair = pal::rust; apron = true; break;
            case NpcRoleId::Cora:    coat = pal::awningRed; accent = pal::gold; hair = pal::hair; break;
            case NpcRoleId::Vespera: coat = pal::leafDark; accent = pal::jade; hair = pal::violet; break;
            case NpcRoleId::Thorne:  coat = pal::iron; accent = pal::frostDk; hair = pal::stoneB; armor = true; break;
            case NpcRoleId::Aldous:  coat = pal::violetDk; accent = pal::gold; hair = pal::stoneHi; break;
            case NpcRoleId::Tobias:  coat = pal::woodMid; accent = pal::plasterWm; hair = pal::boneDim; apron = true; break;
        }

        // Boots & trousers/skirt
        DrawRectangle(x - 4, y - 10, 4, 10, pal::outline);
        DrawRectangle(x + 1, y - 10, 4, 10, pal::outline);
        if (roleId == NpcRoleId::Odile || roleId == NpcRoleId::Hilda || roleId == NpcRoleId::Vespera) {
            DrawRectangle(x - 6, y - 13, 12, 10, pal::outline);
            DrawRectangle(x - 5, y - 12, 10, 8, pal::trousers);
        } else {
            DrawRectangle(x - 3, y - 9, 2, 5, pal::trousers);
            DrawRectangle(x + 2, y - 9, 2, 5, pal::trousers);
        }
        DrawRectangle(x - 3, y - 4, 2, 3, pal::boots);
        DrawRectangle(x + 2, y - 4, 2, 3, pal::boots);

        // Torso
        DrawRectangle(x - 6, y - 21 + sway, 12, 11, pal::outline);
        DrawRectangle(x - 5, y - 20 + sway, 10, 9, coat);
        if (apron) {
            DrawRectangle(x - 3, y - 19 + sway, 6, 12 - sway, accent);
        } else if (armor) {
            DrawRectangle(x - 5, y - 20 + sway, 10, 4, pal::stoneB);
            DrawRectangle(x - 2, y - 16 + sway, 4, 5, accent);
        } else {
            DrawRectangle(x - 2, y - 20 + sway, 4, 8, accent);
        }
        DrawRectangle(x - 5, y - 13 + sway, 10, 2, pal::belt);

        // Arms & hands
        DrawRectangle(x - 8, y - 19 + sway, 3, 7, pal::outline);
        DrawRectangle(x - 7, y - 18 + sway, 2, 4, coat);
        DrawRectangle(x - 7, y - 14 + sway, 2, 2, pal::skin);
        DrawRectangle(x + 5, y - 19 + sway, 3, 7, pal::outline);
        DrawRectangle(x + 5, y - 18 + sway, 2, 4, coat);
        DrawRectangle(x + 5, y - 14 + sway, 2, 2, pal::skin);

        if (lantern) {
            int lx = x - 8, ly = y - 13 + sway;
            DrawRectangle(lx - 1, ly, 4, 5, pal::outline);
            DrawRectangle(lx, ly + 1, 2, 3, pal::amber);
            BeginBlendMode(BLEND_ADDITIVE);
            DrawCircleGradient({float(lx + 1), float(ly + 2)}, 12, {255, 165, 70, 40}, {255, 165, 70, 0});
            EndBlendMode();
        }

        // Head & hair
        DrawRectangle(x - 4, y - 29 + sway, 8, 8, pal::outline);
        DrawRectangle(x - 3, y - 28 + sway, 6, 7, pal::skin);
        DrawRectangle(x - 4, y - 29 + sway, 8, 3, hair);
        if (bun) DrawRectangle(x - 2, y - 31 + sway, 4, 2, hair);
        DrawPixel(x - 2, y - 25 + sway, pal::eye);
        DrawPixel(x + 1, y - 25 + sway, pal::eye);
    }

    void drawPrompt(float time, const char* txt = "E Talk") const {
        int x = int(std::round(pos.x));
        int y = int(std::round(pos.y)) - 39 + int(std::sin(time * 4.0f) * 1.2f);
        int tw = MeasureText(txt, 10);
        int bw = tw + 8;
        DrawRectangle(x - bw / 2, y - 1, bw, 13, pal::uiInk);
        DrawRectangleLines(x - bw / 2, y - 1, bw, 13, pal::gold);
        DrawText(txt, x - tw / 2, y + 1, 10, pal::bone);
    }
};

} // namespace hg
