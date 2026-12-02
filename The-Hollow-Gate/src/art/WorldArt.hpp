#pragma once
// Painterly pre-baked pixel-art world sprites & smooth organic ground generator.
// Matches the handcrafted dark-fantasy ARPG style: curved grass/dirt transitions,
// irregular flagstones, clustered leafy trees, merchant wagons, watermill wheel,
// watchtower ruins, and glowing Hollow Gate.

#include "art/Palette.hpp"
#include "art/PixelMap.hpp"
#include "world/MapData.hpp"

namespace hg {

struct WorldObject {
    ObjKind kind;
    Vector2 pos;
    Rectangle foot;
    Rectangle upper;
    float baseY = 0.0f;
    float fadeAlpha = 1.0f;
    int tag = 0;
    bool active = true;
    std::string label;
};

namespace world_art {

// Smooth organic terrain painter (zero rigid 16px tile grids!)
inline Image buildGroundImage(const std::array<const char*, 100>& tiles) {
    Image img = GenImageColor(MAP_W, MAP_H, pal::grassA);
    Color* px = static_cast<Color*>(img.data);

    auto tileAt = [&](int tx, int ty) -> char {
        tx = std::clamp(tx, 0, MAP_TILES_W - 1);
        ty = std::clamp(ty, 0, MAP_TILES_H - 1);
        return tiles[ty][tx];
    };

    // Smooth neighborhood fraction for a given tile char using bilinear + noise warp
    auto maskWeight = [&](float wx, float wy, char target) -> float {
        float n = (fbmNoise(wx * 0.045f, wy * 0.045f, 303) - 0.5f) * 14.0f;
        float gx = (wx + n) / float(TILE) - 0.5f;
        float gy = (wy + n * 0.8f) / float(TILE) - 0.5f;
        int x0 = int(std::floor(gx)), y0 = int(std::floor(gy));
        float fx = gx - x0, fy = gy - y0;
        auto isT = [&](int tx, int ty) { return tileAt(tx, ty) == target ? 1.0f : 0.0f; };
        float a = isT(x0, y0), b = isT(x0 + 1, y0);
        float c = isT(x0, y0 + 1), d = isT(x0 + 1, y0 + 1);
        return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
    };

    for (int wy = 0; wy < MAP_H; ++wy) {
        int ty = wy / TILE;
        int ly = wy % TILE;
        for (int wx = 0; wx < MAP_W; ++wx) {
            int tx = wx / TILE;
            int lx = wx % TILE;
            char cur = tileAt(tx, ty);
            uint32_t h = hash2d(wx, wy, 777);
            float nLarge = fbmNoise(wx * 0.025f, wy * 0.025f, 55);
            float nDetail = fbmNoise(wx * 0.14f, wy * 0.14f, 99);

            // Base lush meadow grass with organic dappled moss & subtle 2px blade clusters
            Color col = pal::grassA;
            if (nLarge < 0.38f) col = pal::grassDk;
            else if (nLarge > 0.62f) col = pal::grassB;
            if (nDetail > 0.68f && nLarge > 0.45f) col = pal::grassHi;
            if ((hash2d(wx / 2, wy, 513) & 63u) == 0u && (wx % 2 == 0)) col = pal::tallGrass;
            if ((hash2d(wx / 3, wy / 3, 619) & 1023u) == 7u && (wx % 3 == 1) && (wy % 3 == 1)) {
                col = (h % 2 == 0) ? pal::bone : pal::amber; // sparse wildflower bud
            }

            // Smooth organic dirt road & paths
            float roadW = maskWeight(float(wx), float(wy), '=');
            if (roadW > 0.42f) {
                if (roadW < 0.50f) {
                    col = pal::grassDk; // soft shadow lip where grass overhangs dirt road
                } else {
                    col = (nDetail > 0.56f) ? pal::dirtB : (nDetail < 0.34f ? pal::dirtDk : pal::dirtA);
                    if (nLarge > 0.66f && (h % 5 == 0)) col = pal::dirtHi;
                    if ((h & 63u) == 0u) col = pal::stoneA; // tiny road pebble
                }
            }

            // Organic village square plaza: warm packed earth with irregular flagstones
            float cobbleW = maskWeight(float(wx), float(wy), 'c');
            if (cobbleW > 0.45f) {
                if (cobbleW < 0.53f) {
                    col = pal::dirtDk;
                } else {
                    // Irregular rounded stone pavers embedded organically in earth
                    int cellX = wx / 9;
                    int cellY = wy / 7;
                    uint32_t sh = hash2d(cellX, cellY, 808);
                    int cx = cellX * 9 + 4 + int(sh % 3) - 1;
                    int cy = cellY * 7 + 3 + int((sh >> 2) % 3) - 1;
                    float dx = (wx - cx) / 3.6f;
                    float dy = (wy - cy) / 2.6f;
                    if ((sh % 5 != 0) && (dx * dx + dy * dy <= 0.85f)) {
                        if (dy < -0.45f) col = pal::stoneB;
                        else if (dy > 0.45f) col = pal::stoneDk;
                        else col = (sh % 3 == 0) ? pal::stoneB : pal::stoneA;
                    } else {
                        col = (nDetail > 0.5f) ? pal::dirtA : pal::dirtDk;
                        if ((h % 29) == 0) col = pal::grassDk;
                    }
                }
            }

            // Smooth tall grass / meadow reed bed
            float reedW = maskWeight(float(wx), float(wy), ',');
            if (reedW > 0.46f && roadW <= 0.42f) {
                if ((h % 3) != 0) col = (nDetail > 0.5f) ? pal::leafLight : pal::leafMid;
                if ((wx + wy) % 3 == 0 && (h & 7u) == 0u) col = pal::tallGrass;
            }

            // River Wend (water + foam bank)
            if (cur == '~') {
                if (ty == 58 || ty == 59) {
                    // Timber bridge deck
                    col = (lx % 5 == 0) ? pal::woodDark : ((h % 3 == 0) ? pal::woodLight : pal::woodMid);
                    if (ty == 58 && ly < 2) col = pal::woodDark;
                    if (ty == 59 && ly > 13) col = pal::woodDark;
                } else if (ty == 79 || ty == 80) {
                    // Stepping-stone ford
                    col = (nDetail > 0.5f) ? pal::waterA : pal::waterDk;
                    int sx = wx % 10, sy = wy % 9;
                    if ((sx - 5) * (sx - 5) + (sy - 4) * (sy - 4) <= 13) {
                        col = (sy < 3) ? pal::stoneB : pal::stoneA;
                    }
                } else {
                    bool edge = (tileAt(tx - 1, ty) != '~') || (tileAt(tx + 1, ty) != '~');
                    col = (edge && (lx < 3 || lx > 12) && (h % 3 != 0))
                        ? pal::waterFoam
                        : (nDetail > 0.55f ? pal::waterB : (nLarge < 0.4f ? pal::waterDk : pal::waterA));
                }
            }

            // Cliff / stone wall ledges ('#')
            if (cur == '#') {
                int step = wy % 12;
                col = (step < 3) ? pal::stoneB : (step > 9 ? pal::stoneDk : pal::stoneA);
                if (wx % 11 == 0 && step >= 3) col = pal::stoneDk;
                if (ly < 3 && tileAt(tx, ty - 1) != '#') col = pal::leafMid; // mossy cliff top
            }

            // Forest solid boundary ('T') -> deep forest shadow floor
            if (cur == 'T') {
                col = (nDetail > 0.5f) ? pal::leafDeep : pal::grassDk;
            }

            // Wooden fences ('f')
            if (cur == 'f') {
                if (ly >= 6 && ly <= 8) col = pal::woodMid;
                if (ly >= 11 && ly <= 12) col = pal::woodDark;
                if (lx >= 6 && lx <= 9 && ly >= 2 && ly <= 14) col = pal::woodLight;
            }

            px[wy * MAP_W + wx] = col;
        }
    }
    return img;
}

// Pre-baked painterly sprite cache for buildings, trees, ruins, and props
struct WorldSpriteBank {
    Texture2D treeLushBase{}, treeLushCanopy{};
    Texture2D treePineBase{}, treePineCanopy{};
    Texture2D merchantWagon{};
    Texture2D millWheel{};
    Texture2D wellTex{};
    Texture2D watchtowerBase{}, watchtowerUpper{};
    Texture2D sluiceTex{};
    Texture2D surveyStoneTex{};
    Texture2D hollowGateTex{};
    Texture2D rockTex{};
    Texture2D reedTex{};
    Texture2D flourCartTex{};
    bool loaded = false;

    void build() {
        if (loaded) return;

        // 1. Lush Oak/Village Tree (54x68): gnarled trunk + layered sunlit foliage clusters
        {
            PixelCanvas b(54, 68);
            b.ellipse(27, 63, 14, 4, {16, 12, 22, 110});
            b.rect(23, 44, 8, 19, pal::woodDark);
            b.rect(24, 44, 4, 18, pal::woodMid);
            b.rect(25, 45, 2, 16, pal::woodLight);
            // Roots
            b.rect(20, 59, 4, 4, pal::woodDark);
            b.rect(30, 59, 4, 4, pal::woodDark);
            b.addOutline();
            treeLushBase = b.upload();

            PixelCanvas u(54, 68);
            u.leafCluster(27, 30, 16.0f, pal::leafDeep, pal::leafDark, pal::leafMid, pal::leafLight, 101);
            u.leafCluster(17, 29, 10.5f, pal::leafDeep, pal::leafDark, pal::leafMid, pal::leafLight, 102);
            u.leafCluster(37, 29, 10.5f, pal::leafDeep, pal::leafDark, pal::leafMid, pal::leafLight, 103);
            u.leafCluster(26, 19, 12.5f, pal::leafDark, pal::leafMid, pal::leafLight, pal::leafTip, 104);
            u.leafCluster(21, 15, 7.5f,  pal::leafMid, pal::leafLight, pal::leafTip, pal::leafTip, 105);
            u.addOutline();
            treeLushCanopy = u.upload();
        }

        // 2. Wind-Bent Pine Tree (46x68)
        {
            PixelCanvas b(46, 68);
            b.ellipse(23, 63, 11, 3.5f, {16, 12, 22, 105});
            b.rect(20, 48, 6, 15, pal::woodDark);
            b.rect(21, 48, 2, 14, pal::woodMid);
            b.addOutline();
            treePineBase = b.upload();

            PixelCanvas u(46, 68);
            for (int tier = 0; tier < 4; ++tier) {
                int cy = 46 - tier * 10;
                float r = 13.5f - tier * 2.4f;
                u.leafCluster(23 - (tier == 3 ? 1 : 0), cy, r, pal::leafDeep, pal::leafDark, pal::leafMid, pal::leafLight, 200 + tier);
                u.leafCluster(23 - int(r * 0.4f), cy + 2, r * 0.55f, pal::leafDeep, pal::leafDark, pal::leafMid, pal::leafTip, 210 + tier);
                u.leafCluster(23 + int(r * 0.4f), cy + 2, r * 0.55f, pal::leafDeep, pal::leafDark, pal::leafMid, pal::leafLight, 220 + tier);
            }
            u.addOutline();
            treePineCanopy = u.upload();
        }

        // 3. Merchant Wagon with Red-Striped Awning (74x52, inspired by Image 3)
        {
            PixelCanvas c(74, 52);
            c.ellipse(37, 47, 30, 5, {16, 12, 22, 115});
            // Wagon wheels
            c.ellipse(20, 41, 7, 7, pal::woodDark);
            c.ellipse(20, 41, 4, 4, pal::woodLight);
            c.ellipse(54, 41, 7, 7, pal::woodDark);
            c.ellipse(54, 41, 4, 4, pal::woodLight);
            // Wooden cart body & counter goods
            c.stoneBlock(14, 24, 46, 18, pal::woodDark, pal::woodMid, pal::woodLight, 301);
            c.rect(18, 30, 38, 9, pal::woodDark);
            // Tiny crates & potions on counter
            c.rect(21, 31, 6, 6, pal::jade);
            c.rect(29, 32, 5, 5, pal::amber);
            c.rect(38, 31, 8, 6, pal::woodHi);
            c.rect(48, 32, 5, 5, pal::frost);
            // Red & cream striped pitched awning
            for (int y = 8; y < 26; ++y) {
                int inset = std::max(0, (22 - y) / 2);
                for (int x = 10 + inset; x < 64 - inset; ++x) {
                    bool stripe = ((x / 6) % 2 == 0);
                    Color ac = stripe ? (y < 14 ? pal::awningHi : pal::awningRed) : (y < 14 ? pal::plasterHi : pal::plasterWm);
                    c.set(x, y, ac);
                }
            }
            // Gold trim & lantern on awning corner
            c.rect(12, 25, 50, 2, pal::gold);
            c.rect(61, 25, 4, 5, pal::amber);
            c.addOutline();
            merchantWagon = c.upload();
        }

        // 4. Watermill Wheel (28x28)
        {
            PixelCanvas c(28, 28);
            c.ellipse(14, 14, 12, 12, pal::woodDark);
            c.ellipse(14, 14, 9, 9, {0, 0, 0, 0});
            for (int a = 0; a < 8; ++a) {
                float rad = a * (PI / 4.0f);
                for (int r = 2; r <= 12; ++r) {
                    c.set(14 + int(std::round(std::cos(rad) * r)), 14 + int(std::round(std::sin(rad) * r)), pal::woodMid);
                }
            }
            c.ellipse(14, 14, 4, 4, pal::iron);
            c.ellipse(14, 14, 2, 2, pal::woodLight);
            c.addOutline();
            millWheel = c.upload();
        }

        // 5. Stone Well (30x34)
        {
            PixelCanvas c(30, 34);
            c.ellipse(15, 30, 12, 4, {16, 12, 22, 105});
            c.stoneBlock(4, 20, 22, 11, pal::stoneDk, pal::stoneA, pal::stoneB, 401);
            c.rect(7, 21, 16, 3, pal::waterA);
            c.rect(6, 7, 2, 14, pal::woodDark);
            c.rect(22, 7, 2, 14, pal::woodDark);
            c.stoneBlock(3, 3, 24, 6, pal::slateDk, pal::slateRoof, pal::slateLt, 402);
            c.addOutline();
            wellTex = c.upload();
        }

        // 6. Ruined Watchtower (64x78)
        {
            PixelCanvas b(64, 78);
            b.ellipse(32, 73, 24, 6, {16, 12, 22, 120});
            b.stoneBlock(12, 44, 40, 29, pal::stoneDk, pal::stoneA, pal::stoneB, 501);
            b.rect(24, 52, 16, 21, pal::hoodInner);
            b.leafCluster(15, 62, 6.0f, pal::leafDeep, pal::leafDark, pal::leafMid, pal::leafLight, 502);
            b.addOutline();
            watchtowerBase = b.upload();

            PixelCanvas u(64, 78);
            u.stoneBlock(10, 16, 44, 30, pal::stoneDk, pal::stoneA, pal::stoneB, 503);
            // Jagged broken battlements on top
            u.stoneBlock(10, 8, 10, 9, pal::stoneDk, pal::stoneB, pal::stoneHi, 504);
            u.stoneBlock(28, 11, 11, 6, pal::stoneDk, pal::stoneA, pal::stoneB, 505);
            u.stoneBlock(44, 7, 10, 10, pal::stoneDk, pal::stoneB, pal::stoneHi, 506);
            u.leafCluster(46, 28, 7.0f, pal::leafDeep, pal::leafDark, pal::leafMid, pal::leafLight, 507);
            u.addOutline();
            watchtowerUpper = u.upload();
        }

        // 7. Upstream Sluice Gate (38x34)
        {
            PixelCanvas c(38, 34);
            c.stoneBlock(3, 12, 32, 20, pal::stoneDk, pal::stoneA, pal::stoneB, 601);
            c.rect(10, 14, 18, 16, pal::woodDark);
            c.rect(12, 16, 14, 12, pal::woodMid);
            c.rect(17, 4, 4, 12, pal::iron);
            c.rect(13, 4, 12, 3, pal::gold);
            c.addOutline();
            sluiceTex = c.upload();
        }

        // 8. Royal Survey Stone (24x32)
        {
            PixelCanvas c(24, 32);
            c.ellipse(12, 29, 9, 3, {16, 12, 22, 110});
            c.stoneBlock(5, 6, 14, 23, pal::stoneDk, pal::stoneA, pal::stoneHi, 701);
            // Engraved glowing royal crest
            c.rect(9, 12, 6, 6, pal::gold);
            c.rect(10, 13, 4, 4, pal::frost);
            c.leafCluster(6, 26, 4.0f, pal::leafDeep, pal::leafDark, pal::leafMid, pal::leafLight, 702);
            c.addOutline();
            surveyStoneTex = c.upload();
        }

        // 9. The Hollow Gate Archway (72x74)
        {
            PixelCanvas c(72, 74);
            c.ellipse(36, 68, 30, 7, {16, 12, 22, 125});
            c.stoneBlock(8, 22, 16, 46, pal::stoneDk, pal::stoneA, pal::stoneB, 801);
            c.stoneBlock(48, 22, 16, 46, pal::stoneDk, pal::stoneA, pal::stoneB, 802);
            c.stoneBlock(12, 10, 48, 15, pal::stoneDk, pal::stoneB, pal::stoneHi, 803);
            // Royal crest carved into keystone
            c.rect(31, 13, 10, 8, pal::gold);
            c.rect(33, 15, 6, 4, pal::violet);
            // Portal void
            c.ellipse(36, 46, 13, 21, pal::violetDk);
            c.ellipse(36, 46, 9, 16, pal::violet);
            c.ellipse(36, 46, 5, 11, pal::frost);
            c.addOutline();
            hollowGateTex = c.upload();
        }

        // 10. Mossy Boulder Cluster (26x22)
        {
            PixelCanvas c(26, 22);
            c.ellipse(13, 18, 10, 3, {16, 12, 22, 95});
            c.stoneBlock(3, 8, 13, 11, pal::stoneDk, pal::stoneA, pal::stoneB, 901);
            c.stoneBlock(12, 11, 10, 8, pal::stoneDk, pal::stoneA, pal::stoneHi, 902);
            c.leafCluster(8, 8, 4.2f, pal::leafDeep, pal::leafDark, pal::leafMid, pal::leafLight, 903);
            c.addOutline();
            rockTex = c.upload();
        }

        // 11. River Reeds (20x22)
        {
            PixelCanvas c(20, 22);
            for (int i = 0; i < 6; ++i) {
                int rx = 3 + i * 3;
                int h = 11 + (i % 3) * 3;
                c.rect(rx, 20 - h, 1, h, (i % 2 == 0) ? pal::leafMid : pal::leafLight);
                if (i % 2 == 1) c.rect(rx - 1, 20 - h, 3, 4, pal::woodMid);
            }
            reedTex = c.upload();
        }

        // 12. Flour Cart (34x24)
        {
            PixelCanvas c(34, 24);
            c.ellipse(17, 21, 13, 3, {16, 12, 22, 105});
            c.stoneBlock(6, 11, 20, 8, pal::woodDark, pal::woodMid, pal::woodLight, 950);
            // Stacked flour sacks
            c.ellipse(12, 10, 5, 4, pal::plasterWm);
            c.ellipse(20, 10, 5, 4, pal::plasterHi);
            c.ellipse(16, 7, 4, 3, pal::bone);
            c.ellipse(11, 19, 4, 4, pal::woodDark);
            c.ellipse(23, 19, 4, 4, pal::woodDark);
            c.addOutline();
            flourCartTex = c.upload();
        }

        loaded = true;
    }

    void unload() {
        if (!loaded) return;
        for (Texture2D* t : {
            &treeLushBase, &treeLushCanopy, &treePineBase, &treePineCanopy,
            &merchantWagon, &millWheel, &wellTex, &watchtowerBase, &watchtowerUpper,
            &sluiceTex, &surveyStoneTex, &hollowGateTex, &rockTex, &reedTex, &flourCartTex
        }) {
            if (t->id) UnloadTexture(*t);
        }
        loaded = false;
    }
};

// Animated water ripples
inline void drawAnimatedWater(const std::array<const char*, 100>& tiles, Rectangle view, float time) {
    int tx0 = std::max(0, int(view.x) / TILE);
    int ty0 = std::max(0, int(view.y) / TILE);
    int tx1 = std::min(MAP_TILES_W - 1, int(view.x + view.width) / TILE + 1);
    int ty1 = std::min(MAP_TILES_H - 1, int(view.y + view.height) / TILE + 1);

    for (int ty = ty0; ty <= ty1; ++ty) {
        if (ty == 58 || ty == 59) continue;
        for (int tx = tx0; tx <= tx1; ++tx) {
            if (tiles[ty][tx] != '~') continue;
            int px = tx * TILE + ((tx * 7 + ty * 13) % 9);
            int py = ty * TILE + int(std::fmod(time * 12.0f + float((tx * 5 + ty * 3) % 16), 14.0f));
            DrawRectangle(px, py, 5, 1, {0x7e, 0xb5, 0xcc, 115});
        }
    }
}

inline void drawInnBase(Vector2 pos, float time) {
    int cx = int(std::round(pos.x));
    int by = int(std::round(pos.y));
    int left = cx - 56;

    DrawRectangle(left - 2, by - 4, 116, 6, {16, 12, 22, 95});
    DrawRectangle(cx - 14, by - 2, 28, 7, pal::outline);
    DrawRectangle(cx - 13, by - 1, 26, 5, pal::stoneB);
    DrawRectangle(cx - 13, by + 3, 26, 1, pal::stoneDk);

    DrawRectangle(left, by - 36, 112, 36, pal::outline);
    DrawRectangle(left + 1, by - 35, 110, 34, pal::plasterWm);
    DrawRectangle(left + 1, by - 7, 110, 6, pal::stoneA);
    DrawRectangle(left + 1, by - 7, 110, 1, pal::stoneB);
    for (int px : {left + 1, left + 35, cx - 12, cx + 10, left + 75, left + 107}) {
        DrawRectangle(px, by - 35, 4, 29, pal::woodDark);
        DrawRectangle(px + 1, by - 35, 2, 28, pal::woodMid);
    }
    DrawRectangle(left + 1, by - 35, 110, 4, pal::woodDark);
    DrawRectangle(left + 1, by - 34, 110, 2, pal::woodMid);

    // 20x34 doorway
    DrawRectangle(cx - 11, by - 35, 22, 35, pal::outline);
    DrawRectangle(cx - 10, by - 34, 20, 34, pal::woodDark);
    DrawRectangle(cx - 8, by - 32, 16, 32, {0x2e, 0x1e, 0x16, 255});
    DrawRectangle(cx - 2, by - 32, 1, 32, pal::outline);
    DrawRectangle(cx + 3, by - 32, 1, 32, pal::outline);
    DrawRectangle(cx - 8, by - 25, 16, 2, pal::iron);
    DrawRectangle(cx - 8, by - 10, 16, 2, pal::iron);
    DrawRectangle(cx + 5, by - 18, 2, 3, pal::gold);

    float flicker = 0.85f + 0.15f * std::sin(time * 7.3f);
    Color winGlow{pal::amber.r, uint8_t(pal::amber.g * flicker), uint8_t(pal::amber.b * flicker), 255};
    for (int wx : {left + 11, left + 85}) {
        int wy = by - 26;
        DrawRectangle(wx - 1, wy - 1, 16, 14, pal::outline);
        DrawRectangle(wx, wy, 14, 12, pal::woodDark);
        DrawRectangle(wx + 2, wy + 2, 10, 8, winGlow);
        DrawRectangle(wx + 6, wy + 2, 2, 8, pal::woodDark);
        DrawRectangle(wx + 2, wy + 5, 10, 2, pal::woodDark);
        DrawRectangle(wx - 1, wy + 12, 16, 3, pal::woodMid);
        DrawRectangle(wx + 1, wy + 11, 12, 1, pal::leafLight);
    }

    BeginBlendMode(BLEND_ADDITIVE);
    DrawCircleGradient({float(left + 18), float(by + 6)}, 30, {255, 155, 65, uint8_t(50 * flicker)}, {255, 155, 65, 0});
    DrawCircleGradient({float(left + 92), float(by + 6)}, 30, {255, 155, 65, uint8_t(50 * flicker)}, {255, 155, 65, 0});
    DrawCircleGradient({float(cx), float(by + 4)}, 26, {255, 165, 75, 45}, {255, 165, 75, 0});
    EndBlendMode();
}

inline void drawInnUpper(Vector2 pos, float time, float alpha) {
    int cx = int(std::round(pos.x));
    int by = int(std::round(pos.y));
    int left = cx - 56;
    uint8_t a = uint8_t(255.0f * alpha);
    auto tintA = [&](Color c) -> Color { return {c.r, c.g, c.b, uint8_t((int(c.a) * a) / 255)}; };

    DrawRectangle(left - 2, by - 62, 116, 27, tintA(pal::outline));
    DrawRectangle(left - 1, by - 61, 114, 25, tintA(pal::plasterWm));
    for (int px : {left - 1, left + 35, cx - 2, left + 75, left + 109}) {
        DrawRectangle(px, by - 61, 4, 25, tintA(pal::woodDark));
    }
    DrawRectangle(left - 1, by - 39, 114, 3, tintA(pal::woodMid));

    float flicker = 0.88f + 0.12f * std::sin(time * 6.1f + 1.4f);
    Color winGlow = tintA({pal::amber.r, uint8_t(pal::amber.g * flicker), uint8_t(pal::amber.b * flicker), 255});
    for (int wx : {left + 13, cx - 7, left + 83}) {
        int wy = by - 55;
        DrawRectangle(wx - 1, wy - 1, 14, 12, tintA(pal::outline));
        DrawRectangle(wx, wy, 12, 10, tintA(pal::woodDark));
        DrawRectangle(wx + 2, wy + 2, 8, 6, winGlow);
        DrawRectangle(wx + 5, wy + 2, 2, 6, tintA(pal::woodDark));
    }

    int chX = left + 88;
    int chY = by - 102;
    DrawRectangle(chX, chY, 12, 24, tintA(pal::outline));
    DrawRectangle(chX + 1, chY + 1, 10, 22, tintA(pal::stoneA));
    DrawRectangle(chX - 1, chY, 14, 3, tintA(pal::stoneB));
    for (int s = 0; s < 3; ++s) {
        float phase = std::fmod(time * 0.45f + s * 0.33f, 1.0f);
        int sx = chX + 5 + int(phase * 10.0f + std::sin(time * 2.0f + s) * 2.0f);
        int sy = chY - 3 - int(phase * 18.0f);
        uint8_t sa = uint8_t((1.0f - phase) * 95.0f * alpha);
        DrawCircle(sx, sy, 3.0f + phase * 3.0f, {205, 200, 195, sa});
    }

    for (int row = 0; row < 34; ++row) {
        int ry = by - 94 + row;
        int inset = std::max(0, (32 - row) / 2);
        int rx = left - 6 + inset;
        int rw = 124 - inset * 2;
        Color rc = (row < 3 || row % 5 == 0) ? pal::slateDk : (row % 2 == 0) ? pal::slateRoof : pal::slateLt;
        DrawRectangle(rx - 1, ry, rw + 2, 1, tintA(pal::outline));
        DrawRectangle(rx, ry, rw, 1, tintA(rc));
    }
    DrawRectangle(left - 7, by - 62, 126, 2, tintA(pal::woodDark));

    // Swinging bed sign
    int brX = left + 112, brY = by - 46;
    DrawRectangle(brX - 2, brY, 14, 2, tintA(pal::iron));
    DrawRectangle(brX - 2, brY + 2, 2, 6, tintA(pal::iron));
    float rad = (6.0f * std::sin(time * 1.7f) + 1.8f * std::sin(time * 4.3f)) * DEG2RAD;
    float s = std::sin(rad), c = std::cos(rad);
    Vector2 hook{float(brX + 8), float(brY + 2)};
    auto rotPt = [&](float lx, float ly) -> Vector2 { return {hook.x + lx * c - ly * s, hook.y + lx * s + ly * c}; };
    DrawLineEx(hook, rotPt(0.0f, 3.0f), 1.0f, tintA(pal::iron));
    Vector2 tl = rotPt(-7, 3), tr = rotPt(7, 3), bl = rotPt(-7, 14), br = rotPt(7, 14);
    DrawTriangle(tl, bl, br, tintA(pal::woodDark));
    DrawTriangle(tl, br, tr, tintA(pal::woodDark));
    Vector2 itl = rotPt(-5, 5), itr = rotPt(5, 5), ibl = rotPt(-5, 12), ibr = rotPt(5, 12);
    DrawTriangle(itl, ibl, ibr, tintA(pal::woodLight));
    DrawTriangle(itl, ibr, itr, tintA(pal::woodLight));
    DrawLineEx(rotPt(-3, 8), rotPt(3, 8), 2.0f, tintA(pal::bone));
}

inline void drawBuildingBase(ObjKind kind, Vector2 pos, float time, bool millRestored, bool bakeryOpen) {
    int cx = int(std::round(pos.x));
    int by = int(std::round(pos.y));
    int w = (kind == ObjKind::TownHall || kind == ObjKind::GuildHall) ? 96 : (kind == ObjKind::Bakery || kind == ObjKind::MillHouse) ? 84 : 76;
    int left = cx - w / 2;

    DrawRectangle(left - 2, by - 3, w + 4, 5, {16, 12, 22, 90});
    DrawRectangle(left, by - 32, w, 32, pal::outline);
    Color wallCol = (kind == ObjKind::Smithy) ? pal::stoneA : (kind == ObjKind::Bakery && bakeryOpen) ? pal::plasterWm : pal::plaster;
    DrawRectangle(left + 1, by - 31, w - 2, 30, wallCol);
    DrawRectangle(left + 1, by - 6, w - 2, 5, pal::stoneDk);
    DrawRectangle(left + 1, by - 31, 3, 25, pal::woodDark);
    DrawRectangle(left + w - 4, by - 31, 3, 25, pal::woodDark);

    // Doorway (18x30)
    DrawRectangle(cx - 10, by - 31, 20, 31, pal::outline);
    DrawRectangle(cx - 9, by - 30, 18, 30, pal::woodDark);
    DrawRectangle(cx - 7, by - 28, 14, 28, pal::woodMid);
    DrawRectangle(cx + 4, by - 16, 2, 2, pal::gold);

    if (kind == ObjKind::Bakery) {
        int wx = left + 10, wy = by - 24;
        DrawRectangle(wx, wy, 18, 13, pal::outline);
        if (!bakeryOpen) {
            DrawRectangle(wx + 1, wy + 1, 16, 11, pal::woodDark);
            DrawRectangle(wx + 2, wy + 3, 14, 2, pal::woodLight);
            DrawRectangle(wx + 2, wy + 7, 14, 2, pal::woodLight);
            DrawRectangle(wx + 1, wy + 13, 16, 4, pal::woodMid);
        } else {
            // Reopened Bakery: warm amber window + fresh bread loaves on counter!
            DrawRectangle(wx + 1, wy + 1, 16, 11, pal::amber);
            DrawRectangle(wx + 1, wy + 13, 16, 4, pal::woodLight);
            DrawRectangle(wx + 3, wy + 11, 4, 3, pal::gold);
            DrawRectangle(wx + 9, wy + 11, 4, 3, pal::woodHi);
            BeginBlendMode(BLEND_ADDITIVE);
            DrawCircleGradient({float(wx + 9), float(by + 2)}, 22, {255, 165, 70, 38}, {255, 165, 70, 0});
            EndBlendMode();
        }
        DrawRectangle(cx - 19, by - 25, 7, 6, pal::outline);
        DrawRectangle(cx - 18, by - 24, 5, 4, pal::woodMid);
        DrawRectangle(cx - 17, by - 23, 3, 2, bakeryOpen ? pal::amber : pal::plasterDk);
    } else if (kind == ObjKind::Smithy) {
        // Open forge hearth on left side
        DrawRectangle(left + 7, by - 22, 16, 14, pal::outline);
        DrawRectangle(left + 8, by - 21, 14, 12, pal::stoneDk);
        DrawRectangle(left + 10, by - 15, 10, 5, pal::amberGlow);
        // Anvil beside door
        DrawRectangle(cx - 22, by - 6, 8, 5, pal::iron);
        DrawRectangle(cx - 24, by - 7, 12, 2, pal::stoneHi);
    } else if (kind == ObjKind::Alchemist) {
        for (int wx : {left + 10, left + w - 22}) {
            DrawRectangle(wx, by - 23, 12, 11, pal::outline);
            DrawRectangle(wx + 1, by - 22, 10, 9, pal::jade);
        }
    } else {
        for (int wx : {left + 10, left + w - 22}) {
            DrawRectangle(wx, by - 23, 12, 11, pal::outline);
            DrawRectangle(wx + 1, by - 22, 10, 9, pal::slateDk);
            DrawRectangle(wx + 5, by - 22, 2, 9, pal::woodDark);
        }
    }
    (void)millRestored;
    (void)time;
}

inline void drawBuildingUpper(ObjKind kind, Vector2 pos, float time, float alpha, bool bakeryOpen) {
    int cx = int(std::round(pos.x));
    int by = int(std::round(pos.y));
    int w = (kind == ObjKind::TownHall || kind == ObjKind::GuildHall) ? 96 : (kind == ObjKind::Bakery || kind == ObjKind::MillHouse) ? 84 : 76;
    int left = cx - w / 2;
    uint8_t a = uint8_t(255.0f * alpha);
    auto tintA = [&](Color c) -> Color { return {c.r, c.g, c.b, uint8_t((int(c.a) * a) / 255)}; };

    Color roofMain = (kind == ObjKind::TownHall) ? pal::rust : (kind == ObjKind::Alchemist) ? pal::leafMid : (kind == ObjKind::GuildHall) ? pal::awningRed : pal::slateRoof;
    Color roofLt   = (kind == ObjKind::TownHall) ? pal::woodLight : (kind == ObjKind::Alchemist) ? pal::leafLight : (kind == ObjKind::GuildHall) ? pal::awningHi : pal::slateLt;
    Color roofDk   = (kind == ObjKind::TownHall || kind == ObjKind::GuildHall) ? pal::woodDark : pal::slateDk;

    if (kind == ObjKind::Bakery) {
        DrawRectangle(left + 12, by - 66, 10, 18, tintA(pal::outline));
        DrawRectangle(left + 13, by - 65, 8, 16, tintA(pal::stoneA));
        if (bakeryOpen) {
            for (int s = 0; s < 3; ++s) {
                float phase = std::fmod(time * 0.4f + s * 0.33f, 1.0f);
                DrawCircle(left + 17 + int(phase * 8.0f), by - 68 - int(phase * 14.0f), 2.5f + phase * 2.5f, {215, 210, 200, uint8_t((1.0f - phase) * 90.0f * alpha)});
            }
        }
    }

    for (int row = 0; row < 26; ++row) {
        int ry = by - 58 + row;
        int inset = std::max(0, (24 - row) / 2);
        int rx = left - 4 + inset;
        int rw = w + 8 - inset * 2;
        Color rc = (row < 3 || row % 5 == 0) ? roofDk : (row % 2 == 0) ? roofMain : roofLt;
        DrawRectangle(rx - 1, ry, rw + 2, 1, tintA(pal::outline));
        DrawRectangle(rx, ry, rw, 1, tintA(rc));
    }
    DrawRectangle(left - 5, by - 32, w + 10, 2, tintA(pal::woodDark));
}

inline void drawProp(const WorldObject& obj, const WorldSpriteBank& bank, float time, bool millRestored) {
    int x = int(std::round(obj.pos.x));
    int y = int(std::round(obj.pos.y));
    switch (obj.kind) {
        case ObjKind::MerchantWagon:
            DrawTexture(bank.merchantWagon, x - 37, y - 47, WHITE);
            break;
        case ObjKind::Well:
            DrawTexture(bank.wellTex, x - 15, y - 30, WHITE);
            break;
        case ObjKind::RockCluster:
            DrawTexture(bank.rockTex, x - 13, y - 18, WHITE);
            break;
        case ObjKind::ReedCluster:
            DrawTexture(bank.reedTex, x - 10, y - 19, WHITE);
            break;
        case ObjKind::FlourCart:
            if (millRestored) DrawTexture(bank.flourCartTex, x - 17, y - 21, WHITE);
            break;
        case ObjKind::SluiceGate:
            DrawTexture(bank.sluiceTex, x - 19, y - 31, WHITE);
            if (!obj.active) {
                // Raised gate highlight
                DrawRectangle(x - 6, y - 26, 12, 3, pal::frost);
            }
            break;
        case ObjKind::SurveyStone:
            DrawTexture(bank.surveyStoneTex, x - 12, y - 29, WHITE);
            break;
        case ObjKind::HollowGate: {
            DrawTexture(bank.hollowGateTex, x - 36, y - 68, WHITE);
            float p = 0.5f + 0.5f * std::sin(time * 3.0f);
            BeginBlendMode(BLEND_ADDITIVE);
            DrawCircleGradient({float(x), float(y - 22)}, 26.0f + 4.0f * p, {150, 95, 240, uint8_t(65 + 30 * p)}, {150, 95, 240, 0});
            EndBlendMode();
            break;
        }
        case ObjKind::WatchFire: {
            DrawEllipse(x, y, 10, 4, {16, 12, 22, 110});
            DrawRectangle(x - 7, y - 5, 14, 5, pal::stoneDk);
            DrawRectangle(x - 5, y - 4, 10, 3, pal::woodDark);
            if (!obj.active) {
                // Lit campfire!
                float f = 0.85f + 0.15f * std::sin(time * 11.0f);
                DrawTriangle({float(x), float(y - 14 * f)}, {float(x - 5), float(y - 3)}, {float(x + 5), float(y - 3)}, pal::amberGlow);
                DrawTriangle({float(x), float(y - 10 * f)}, {float(x - 3), float(y - 3)}, {float(x + 3), float(y - 3)}, pal::amber);
                BeginBlendMode(BLEND_ADDITIVE);
                DrawCircleGradient({float(x), float(y - 6)}, 34, {255, 140, 50, 55}, {255, 140, 50, 0});
                EndBlendMode();
            }
            break;
        }
        case ObjKind::HerbNode:
            if (obj.active) {
                float bob = std::sin(time * 3.5f + obj.pos.x) * 1.2f;
                DrawEllipse(x, y, 7, 3, {16, 12, 22, 85});
                DrawRectangle(x - 5, y - 7, 10, 6, pal::leafMid);
                DrawRectangle(x - 3, y - 10 + int(bob), 2, 4, pal::jade);
                DrawRectangle(x + 1, y - 9 + int(bob), 2, 3, pal::frost);
                DrawPixel(x, y - 11 + int(bob), pal::bone);
            }
            break;
        case ObjKind::CourierPack:
            if (obj.active) {
                DrawEllipse(x, y, 8, 3, {16, 12, 22, 95});
                DrawRectangle(x - 6, y - 8, 12, 8, pal::outline);
                DrawRectangle(x - 5, y - 7, 10, 6, pal::pouch);
                DrawRectangle(x - 2, y - 6, 4, 3, pal::gold);
                float p = 0.5f + 0.5f * std::sin(time * 4.0f);
                DrawPixel(x, y - 11, Fade(pal::amber, 0.5f + 0.5f * p));
            }
            break;
        case ObjKind::JamDebris:
            if (obj.active) {
                DrawRectangle(x - 14, y - 6, 28, 8, pal::woodDark);
                DrawRectangle(x - 12, y - 8, 22, 5, pal::woodMid);
                DrawRectangle(x - 6, y - 10, 12, 4, pal::violetDk);
            }
            break;
        case ObjKind::Waypost:
            DrawEllipse(x, y, 5, 2, {16, 12, 22, 90});
            DrawRectangle(x - 2, y - 24, 4, 24, pal::outline);
            DrawRectangle(x - 1, y - 23, 2, 22, pal::woodMid);
            DrawRectangle(x - 2, y - 22, 16, 6, pal::outline);
            DrawRectangle(x - 1, y - 21, 13, 4, pal::woodLight);
            DrawPixel(x + 12, y - 19, pal::bone);
            DrawRectangle(x - 12, y - 15, 14, 5, pal::outline);
            DrawRectangle(x - 11, y - 14, 12, 3, pal::woodMid);
            break;
        case ObjKind::LampPost: {
            DrawEllipse(x, y, 4, 2, {16, 12, 22, 85});
            DrawRectangle(x - 2, y - 28, 4, 28, pal::outline);
            DrawRectangle(x - 1, y - 27, 2, 26, pal::iron);
            DrawRectangle(x - 3, y - 31, 6, 5, pal::outline);
            DrawRectangle(x - 2, y - 30, 4, 3, pal::amber);
            float f = 0.88f + 0.12f * std::sin(time * 8.0f + obj.pos.x);
            BeginBlendMode(BLEND_ADDITIVE);
            DrawCircleGradient({float(x), float(y - 28)}, 22, {255, 165, 70, uint8_t(45 * f)}, {255, 165, 70, 0});
            EndBlendMode();
            break;
        }
        case ObjKind::WoodBench:
            DrawEllipse(x, y, 11, 3, {16, 12, 22, 85});
            DrawRectangle(x - 11, y - 8, 22, 7, pal::outline);
            DrawRectangle(x - 10, y - 7, 20, 3, pal::woodLight);
            DrawRectangle(x - 9, y - 4, 2, 3, pal::woodDark);
            DrawRectangle(x + 7, y - 4, 2, 3, pal::woodDark);
            break;
        case ObjKind::CrateStack:
            DrawEllipse(x, y, 9, 3, {16, 12, 22, 85});
            DrawRectangle(x - 9, y - 10, 10, 10, pal::outline);
            DrawRectangle(x - 8, y - 9, 8, 8, pal::woodMid);
            DrawRectangle(x, y - 8, 9, 8, pal::outline);
            DrawRectangle(x + 1, y - 7, 7, 6, pal::woodLight);
            break;
        default: break;
    }
}

} // namespace world_art
} // namespace hg
