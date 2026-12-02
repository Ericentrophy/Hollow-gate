#pragma once
// Full 8-animation directional pixel-art atlas for the Exile (MC).
// Clips: Idle(4), Walk(6), Melee(5), Cast(5), Dodge(5), Hurt(3), Interact(4), Fall(5).
// Authoritative MC design: charcoal hood, brown hair framing eyes, plum mask,
// cropped armored vest with clasps, wrapped forearms, belt pouch, dynamic sash.

#include "art/Palette.hpp"
#include "art/PixelMap.hpp"

namespace hg {

enum class HeroAnim : int {
    Idle = 0,
    Walk = 1,
    Melee = 2,
    Cast = 3,
    Dodge = 4,
    Hurt = 5,
    Interact = 6,
    Fall = 7
};

struct HeroAtlas {
    Texture2D tex{};
    bool loaded = false;

    static constexpr int CELL_W = 24;
    static constexpr int CELL_H = 36;
    static constexpr int ANCHOR_X = 12;
    static constexpr int ANCHOR_Y = 34;

    // Atlas layout:
    // Row 0: Bodies S, N, E, W (cols 0..3); Arms S/N neutral, swingA, swingB, E neutral (cols 4..7)
    // Row 1: Walk Legs S (cols 0..5); W arms neutral (col 7)
    // Row 2: Walk Legs N (cols 0..5); Cast Arms S/N raise (col 6), Cast Arms E raise (col 7)
    // Row 3: Walk Legs E (cols 0..5); Arms E fwd, E back (cols 6..7)
    // Row 4: Walk Legs W (cols 0..5); Arms W fwd, W back (cols 6..7)
    // Row 5: Idle Legs S, N, E, W (cols 0..3); Pouch (col 4); Interact kneel legs S/N (col 5), E (col 6), W (col 7)
    // Row 6: Melee Arms S (cols 0..2: windup, strike, follow), E (cols 3..5), W (cols 6..7) + Dodge Roll frames on Row 7
    // Row 7: Dodge Roll tucked sprite (cols 0..3); Fallen pose S/E (cols 4..5); Cast Arms W raise (col 6)
    static constexpr int ATLAS_W = 8 * CELL_W; // 192
    static constexpr int ATLAS_H = 8 * CELL_H; // 288

    static constexpr std::array<CharPaletteEntry, 24> HERO_PAL{{
        {'o', pal::outline},
        {'h', pal::hood},
        {'H', pal::hoodLight},
        {'d', pal::hoodInner},
        {'r', pal::hair},
        {'R', pal::hairLight},
        {'s', pal::skin},
        {'S', pal::skinShade},
        {'e', pal::eye},
        {'m', pal::mask},
        {'M', pal::maskLight},
        {'v', pal::vest},
        {'V', pal::vestShade},
        {'p', pal::shoulder},
        {'c', pal::clasp},
        {'u', pal::undershirt},
        {'w', pal::wraps},
        {'W', pal::wrapBand},
        {'b', pal::belt},
        {'k', pal::buckle},
        {'P', pal::pouch},
        {'t', pal::trousers},
        {'T', pal::trouserLt},
        {'B', pal::boots},
    }};

    static constexpr std::array<const char*, 20> BODY_S{{
        ".....oooooo.....",
        "....ohHHHHho....",
        "...ohHhhhhHho...",
        "...ohdrRRrdho...",
        "..ohdrssssrdho..",
        "..ohrseSSesrho..",
        "..ohrmMMMMmrho..",
        "..ohdmmmmmmdho..",
        "...ohrmmmmrho...",
        "..opprhuuhrppo..",
        ".opppvucucvpppo.",
        ".oVvvvucucvvvVo.",
        ".oVvvvvuuuvvvVo.",
        "..orVvvuuuvvVro.",
        "..or.ouuuuuo.ro.",
        ".....obbbkbo....",
        "....otbtttbto...",
        "....otttTtTto...",
        "....otttttTto...",
        "....otttTtTto..."
    }};

    static constexpr std::array<const char*, 20> BODY_N{{
        ".....oooooo.....",
        "....ohHHHHho....",
        "...ohhhhhhhho...",
        "...ohhhhhhhho...",
        "..ohhhhhhhhhho..",
        "..ohhhhhhhhhho..",
        "..ohhhHhhHhhho..",
        "..ohhhhhhhhhho..",
        "...ohrrrrrrho...",
        "..opprrrrrrppo..",
        ".opppvvrrvvpppo.",
        ".oVvvvrRRrvvvVo.",
        ".oVvvvrrrrvvvVo.",
        "..oVvvvrrvvvVo..",
        "..or.ouuuuuo.ro.",
        ".....obbbbbo....",
        "....otttttTto...",
        "....otttTtTto...",
        "....otttttTto...",
        "....otttTtTto..."
    }};

    static constexpr std::array<const char*, 20> BODY_E{{
        ".....oooooo.....",
        "....ohHHHHho....",
        "...ohhhhhhHho...",
        "...ohhhdrRRdo...",
        "..ohhhdrsssrdo..",
        "..ohhhdrseSrdo..",
        "..ohhhdrmMMmdo..",
        "..ohhhddmmmmdo..",
        "...ohhrrmmmdo...",
        "...ooppvuuupvo..",
        "..opppvvucuvvo..",
        "..oVvvvvucuvvo..",
        "..oVvvvvvvuuvo..",
        "..orrVvvvvuuo...",
        "...r.ouuuuuo....",
        ".....obbbkbo....",
        "....otbttttto...",
        "....otttTTtto...",
        "....ottttttto...",
        "....otttTTtto..."
    }};

    static constexpr std::array<const char*, 10> ARMS_SN_NEUTRAL{{
        ".o............o.",
        "oVo..........oVo",
        "owo..........owo",
        "oWo..........oWo",
        "owo..........owo",
        "oWo..........oWo",
        "owo..........owo",
        "oso..........oso",
        ".o............o.",
        "................"
    }};
    static constexpr std::array<const char*, 10> ARMS_SN_SWING_A{{
        ".o............o.",
        "oVo..........oVo",
        "owo..........owo",
        "oWo..........oW.",
        "owo..........ow.",
        "oWo..........oso",
        "owo...........o.",
        "oso.............",
        ".o..............",
        "................"
    }};
    static constexpr std::array<const char*, 10> ARMS_SN_SWING_B{{
        ".o............o.",
        "oVo..........oVo",
        "owo..........owo",
        ".Wo..........oWo",
        ".wo..........owo",
        "oso..........oWo",
        ".o...........owo",
        ".............oso",
        "..............o.",
        "................"
    }};
    static constexpr std::array<const char*, 10> ARMS_SN_CAST{{
        "oo............oo",
        "oVo..........oVo",
        "owWo........oWwo",
        ".oso........oso.",
        "..o..........o..",
        "................",
        "................",
        "................",
        "................",
        "................"
    }};
    static constexpr std::array<const char*, 10> ARMS_SN_MELEE_WINDUP{{
        "oVo..........oVo",
        "owo..........owo",
        "oWo.........oWo.",
        "oso.........oso.",
        ".o...........o..",
        "................",
        "................",
        "................",
        "................",
        "................"
    }};
    static constexpr std::array<const char*, 10> ARMS_SN_MELEE_STRIKE{{
        ".o............o.",
        "oVo..........oVo",
        "owo...........ow",
        "oWo...........oW",
        "oso............o",
        ".o............oo",
        "................",
        "................",
        "................",
        "................"
    }};

    static constexpr std::array<const char*, 10> ARMS_E_NEUTRAL{{
        "......ooo.......",
        ".....oVVVo......",
        ".....owwwo......",
        ".....owWwo......",
        ".....owwwo......",
        ".....oWwwo......",
        ".....owwwo......",
        "......oso.......",
        "......oo........",
        "................"
    }};
    static constexpr std::array<const char*, 10> ARMS_E_FWD{{
        "......ooo.......",
        ".....oVVVo......",
        "......owwwo.....",
        "......owWwo.....",
        ".......owwwo....",
        ".......oWwwo....",
        "........owwwo...",
        ".........oso....",
        ".........oo.....",
        "................"
    }};
    static constexpr std::array<const char*, 10> ARMS_E_BACK{{
        "......ooo.......",
        ".....oVVVo......",
        "....owwwo.......",
        "....owWwo.......",
        "...owwwo........",
        "...oWwwo........",
        "..owwwo.........",
        "..oso...........",
        "..oo............",
        "................"
    }};
    static constexpr std::array<const char*, 10> ARMS_E_CAST{{
        "......ooo.......",
        ".....oVVVoooo...",
        "......owWwwWso..",
        ".......ooooooo..",
        "................",
        "................",
        "................",
        "................",
        "................",
        "................"
    }};

    static constexpr std::array<const char*, 10> LEGS_SN_IDLE{{
        "...ottt..ttto...",
        "...otTt..tTto...",
        "...ottt..ttto...",
        "....ott..tto....",
        "....oBb..Bbo....",
        "....oBb..Bbo....",
        "....oBb..Bbo....",
        "....oBb..Bbo....",
        "....oBB..BBo....",
        "....ooo..ooo...."
    }};
    static constexpr std::array<const char*, 10> LEGS_SN_KNEEL{{
        "...ottt..ttto...",
        "...oTtT..tTto...",
        "...oBbo..ottto..",
        "...oBBo...oBbo..",
        "...ooo....oBBo..",
        "..........ooo...",
        "................",
        "................",
        "................",
        "................"
    }};

    static constexpr std::array<const std::array<const char*, 10>, 6> LEGS_SN_WALK{{
        {{
            "....ott..tto....",
            "....oTt..tto....",
            "....ott..oBbo...",
            "....oBb..oBBo...",
            "....oBb..ooo....",
            "....oBb.........",
            "....oBb.........",
            "....oBB.........",
            "....oBB.........",
            "....ooo........."
        }},
        {{
            "....ott..tto....",
            "....oTt..tto....",
            "....ott..oBbo...",
            "....oBb..oBbo...",
            "....oBb..oBBo...",
            "....oBb..ooo....",
            "....oBb.........",
            "....oBB.........",
            "....oBB.........",
            "....ooo........."
        }},
        {{
            "....ott..tto....",
            "....ott..tto....",
            "....oTt..Tto....",
            "....oBb..Bbo....",
            "....oBb..Bbo....",
            "....oBb..Bbo....",
            "....oBb..Bbo....",
            "....oBB..BBo....",
            "....ooo..ooo....",
            "................"
        }},
        {{
            "....ott..tto....",
            "....ott..Tto....",
            "...oBbo..tto....",
            "...oBBo..Bbo....",
            "....ooo..Bbo....",
            ".........Bbo....",
            ".........Bbo....",
            ".........BBo....",
            ".........BBo....",
            ".........ooo...."
        }},
        {{
            "....ott..tto....",
            "....ott..Tto....",
            "...oBbo..tto....",
            "...oBbo..Bbo....",
            "...oBBo..Bbo....",
            "....ooo..Bbo....",
            ".........Bbo....",
            ".........BBo....",
            ".........BBo....",
            ".........ooo...."
        }},
        {{
            "....ott..tto....",
            "....ott..tto....",
            "....oTt..Tto....",
            "....oBb..Bbo....",
            "....oBb..Bbo....",
            "....oBb..Bbo....",
            "....oBb..Bbo....",
            "....oBB..BBo....",
            "....ooo..ooo....",
            "................"
        }}
    }};

    static constexpr std::array<const char*, 10> LEGS_E_IDLE{{
        ".....otttto.....",
        ".....otTTto.....",
        ".....otttto.....",
        ".....otttto.....",
        ".....oBBbo......",
        ".....oBBbo......",
        ".....oBBbo......",
        ".....oBBbo......",
        ".....oBBBbo.....",
        ".....oooooo....."
    }};
    static constexpr std::array<const char*, 10> LEGS_E_KNEEL{{
        "....otttto......",
        "...ott.ttto.....",
        "..oBbo..oBbo....",
        "..oBBo...oBBbo..",
        "..oooo...ooooo..",
        "................",
        "................",
        "................",
        "................",
        "................"
    }};

    static constexpr std::array<const std::array<const char*, 10>, 6> LEGS_E_WALK{{
        {{
            "....ott.ttto....",
            "...ott...ttto...",
            "..oBbo....oBbo..",
            "..oBbo....oBbo..",
            ".oBBbo....oBBbo.",
            ".oBBbo.....oBBbo",
            ".oBBBbo....oBBBo",
            ".oooooo....oBBBo",
            "...........ooooo",
            "................"
        }},
        {{
            "....ott.ttto....",
            "....ott..ttto...",
            "...oBbo...oBbo..",
            "...oBbo...oBbo..",
            "..oBBbo...oBBbo.",
            "..oBBbo...oBBBo.",
            "..oBBBbo..oBBBo.",
            "..oooooo..ooooo.",
            "................",
            "................"
        }},
        {{
            ".....otttto.....",
            ".....otTTto.....",
            ".....otttto.....",
            ".....oBBbo......",
            ".....oBBbo......",
            ".....oBBbo......",
            ".....oBBBo......",
            ".....oBBBBbo....",
            ".....ooooooo....",
            "................"
        }},
        {{
            "....ott.ttto....",
            "...ott...ttto...",
            "..oBbo....oBbo..",
            "..oBbo....oBbo..",
            "..oBBbo...oBBbo.",
            "..oBBBo...oBBbo.",
            "..oBBBo...oBBBbo",
            "..oBBBo...oooooo",
            "..ooooo.........",
            "................"
        }},
        {{
            "....ott.ttto....",
            "....ott..ttto...",
            "...oBbo...oBbo..",
            "...oBbo...oBbo..",
            "...oBBbo..oBBbo.",
            "...oBBBo..oBBbo.",
            "...oBBBo..oBBBbo",
            "...ooooo..oooooo",
            "................",
            "................"
        }},
        {{
            ".....otttto.....",
            ".....otTTto.....",
            ".....otttto.....",
            ".....oBBbo......",
            ".....oBBbo......",
            ".....oBBbo......",
            ".....oBBBo......",
            ".....oBBBBbo....",
            ".....ooooooo....",
            "................"
        }}
    }};

    static constexpr std::array<const char*, 5> POUCH_SMALL{{
        ".oo.",
        "oPPo",
        "oPbo",
        "oPPo",
        ".oo."
    }};

    // Compact tucked roll sprite (14x14 centered at y=19..32)
    static constexpr std::array<const char*, 14> DODGE_ROLL_0{{
        "....oooooo....",
        "..oohHHHHhoo..",
        ".ohhhvvvvvhho.",
        "ohhrVvvuuuvvho",
        "ohrsMmvubbvtho",
        "ohdmmvutTTttho",
        ".ohvpvtBBBtho.",
        ".oovvvttBBtoo.",
        "..oowWwwttto..",
        "...oooooooo...",
        "..............",
        "..............",
        "..............",
        ".............."
    }};
    static constexpr std::array<const char*, 14> DODGE_ROLL_1{{
        "....oooooo....",
        "..oottttttto..",
        ".otBBbvvuvbho.",
        "otBboVvvummdho",
        "ottovvuuuuMsho",
        "ohovvhhhdrssho",
        ".ohhhhhHHhhho.",
        ".oowWvvvvvhoo.",
        "..oovvbbttto..",
        "...oooooooo...",
        "..............",
        "..............",
        "..............",
        ".............."
    }};

    void build() {
        if (loaded) return;
        Image img = GenImageColor(ATLAS_W, ATLAS_H, {0, 0, 0, 0});

        // Row 0: Bodies S, N, E, W + Arms
        paintCharMap(img, 0 * CELL_W + 4, 5, BODY_S, HERO_PAL, false);
        paintCharMap(img, 1 * CELL_W + 4, 5, BODY_N, HERO_PAL, false);
        paintCharMap(img, 2 * CELL_W + 4, 5, BODY_E, HERO_PAL, false);
        paintCharMap(img, 3 * CELL_W + 4, 5, BODY_E, HERO_PAL, true);
        paintCharMap(img, 4 * CELL_W + 4, 15, ARMS_SN_NEUTRAL, HERO_PAL, false);
        paintCharMap(img, 5 * CELL_W + 4, 15, ARMS_SN_SWING_A, HERO_PAL, false);
        paintCharMap(img, 6 * CELL_W + 4, 15, ARMS_SN_SWING_B, HERO_PAL, false);
        paintCharMap(img, 7 * CELL_W + 4, 15, ARMS_E_NEUTRAL,  HERO_PAL, false);

        // Row 1: Walk S + W arms neutral
        for (int f = 0; f < 6; ++f) paintCharMap(img, f * CELL_W + 4, 1 * CELL_H + 25, LEGS_SN_WALK[f], HERO_PAL, false);
        paintCharMap(img, 7 * CELL_W + 4, 1 * CELL_H + 15, ARMS_E_NEUTRAL, HERO_PAL, true);

        // Row 2: Walk N + Cast arms
        for (int f = 0; f < 6; ++f) paintCharMap(img, f * CELL_W + 4, 2 * CELL_H + 25, LEGS_SN_WALK[f], HERO_PAL, false);
        paintCharMap(img, 6 * CELL_W + 4, 2 * CELL_H + 14, ARMS_SN_CAST, HERO_PAL, false);
        paintCharMap(img, 7 * CELL_W + 4, 2 * CELL_H + 14, ARMS_E_CAST,  HERO_PAL, false);

        // Row 3 & 4: Walk E/W + E/W arms fwd/back
        for (int f = 0; f < 6; ++f) {
            paintCharMap(img, f * CELL_W + 4, 3 * CELL_H + 25, LEGS_E_WALK[f], HERO_PAL, false);
            paintCharMap(img, f * CELL_W + 4, 4 * CELL_H + 25, LEGS_E_WALK[f], HERO_PAL, true);
        }
        paintCharMap(img, 6 * CELL_W + 4, 3 * CELL_H + 15, ARMS_E_FWD,  HERO_PAL, false);
        paintCharMap(img, 7 * CELL_W + 4, 3 * CELL_H + 15, ARMS_E_BACK, HERO_PAL, false);
        paintCharMap(img, 6 * CELL_W + 4, 4 * CELL_H + 15, ARMS_E_FWD,  HERO_PAL, true);
        paintCharMap(img, 7 * CELL_W + 4, 4 * CELL_H + 15, ARMS_E_BACK, HERO_PAL, true);

        // Row 5: Idle legs (0..3), Pouch (4), Kneel legs (5=S/N, 6=E, 7=W)
        paintCharMap(img, 0 * CELL_W + 4, 5 * CELL_H + 25, LEGS_SN_IDLE,  HERO_PAL, false);
        paintCharMap(img, 1 * CELL_W + 4, 5 * CELL_H + 25, LEGS_SN_IDLE,  HERO_PAL, false);
        paintCharMap(img, 2 * CELL_W + 4, 5 * CELL_H + 25, LEGS_E_IDLE,   HERO_PAL, false);
        paintCharMap(img, 3 * CELL_W + 4, 5 * CELL_H + 25, LEGS_E_IDLE,   HERO_PAL, true);
        paintCharMap(img, 4 * CELL_W + 10, 5 * CELL_H + 20, POUCH_SMALL,  HERO_PAL, false);
        paintCharMap(img, 5 * CELL_W + 4, 5 * CELL_H + 27, LEGS_SN_KNEEL, HERO_PAL, false);
        paintCharMap(img, 6 * CELL_W + 4, 5 * CELL_H + 27, LEGS_E_KNEEL,  HERO_PAL, false);
        paintCharMap(img, 7 * CELL_W + 4, 5 * CELL_H + 27, LEGS_E_KNEEL,  HERO_PAL, true);

        // Row 6: Melee arms S/N windup/strike (0..1), E/W windup/strike (2..5), Cast W (6)
        paintCharMap(img, 0 * CELL_W + 4, 6 * CELL_H + 15, ARMS_SN_MELEE_WINDUP, HERO_PAL, false);
        paintCharMap(img, 1 * CELL_W + 4, 6 * CELL_H + 15, ARMS_SN_MELEE_STRIKE, HERO_PAL, false);
        paintCharMap(img, 2 * CELL_W + 4, 6 * CELL_H + 15, ARMS_E_BACK,          HERO_PAL, false);
        paintCharMap(img, 3 * CELL_W + 4, 6 * CELL_H + 15, ARMS_E_FWD,           HERO_PAL, false);
        paintCharMap(img, 4 * CELL_W + 4, 6 * CELL_H + 15, ARMS_E_BACK,          HERO_PAL, true);
        paintCharMap(img, 5 * CELL_W + 4, 6 * CELL_H + 15, ARMS_E_FWD,           HERO_PAL, true);
        paintCharMap(img, 6 * CELL_W + 4, 6 * CELL_H + 14, ARMS_E_CAST,          HERO_PAL, true);

        // Row 7: Dodge roll poses (cols 0..1)
        paintCharMap(img, 0 * CELL_W + 5, 7 * CELL_H + 20, DODGE_ROLL_0, HERO_PAL, false);
        paintCharMap(img, 1 * CELL_W + 5, 7 * CELL_H + 20, DODGE_ROLL_1, HERO_PAL, false);

        tex = LoadTextureFromImage(img);
        SetTextureFilter(tex, TEXTURE_FILTER_POINT);
        UnloadImage(img);
        loaded = true;
    }

    void unload() {
        if (loaded) {
            UnloadTexture(tex);
            loaded = false;
        }
    }

    Rectangle cellRect(int col, int row) const {
        return {float(col * CELL_W), float(row * CELL_H), float(CELL_W), float(CELL_H)};
    }
};

} // namespace hg
