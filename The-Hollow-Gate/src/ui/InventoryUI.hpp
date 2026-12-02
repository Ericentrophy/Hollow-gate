#pragma once
// Character & Build UI (I):
// Page 0: 10x6 Grid Pack, 4 Equipped Slots, Live Item Comparison & Skill-Link Loss Warning, 6 Crafting Orbs
// Page 1: Socket & Link Editor (swap Active/Support gems cleanly)
// Page 2: Dark-Gold Passive Skill Tree (inspired by reference Image 5)

#include "art/Palette.hpp"
#include "game/Build.hpp"
#include "game/Campaign.hpp"
#include "ui/Hud.hpp"

namespace hg {

struct InventoryUI {
    bool open = false;
    int page = 0; // 0=Pack, 1=Sockets, 2=SkillTree
    int selectedItem = 0;
    int selectedGem = -1;

    static constexpr std::array<Vector2, 7> TREE_POS{{
        {240, 138}, // 0: Exile
        {172, 118}, // 1: Iron Hand
        {118, 92},  // 2: Hard Edge
        {170, 62},  // 3: Executioner
        {240, 82},  // 4: Roadworn
        {314, 152}, // 5: Fleet Foot
        {306, 98}   // 6: Stone Skin
    }};

    Rectangle equipSlotRect(int kind) const {
        return {18.0f + (kind % 2) * 44.0f, 38.0f + (kind / 2) * 52.0f, 38.0f, 44.0f};
    }
    Rectangle packRect() const { return {18.0f, 154.0f, 160.0f, 96.0f}; } // 16px per cell!

    bool update(BuildSystem& build, PlayerStats& p, const CampaignState& camp,
                Vector2 mouseVirt, bool lclick, bool rclick, bool tabPressed, bool salvageKey,
                int numberKey, std::string& outMsg) {
        if (!open) return false;
        if (tabPressed) { page = (page + 1) % 3; return false; }

        if (selectedItem >= int(build.items.size())) selectedItem = build.items.empty() ? -1 : 0;

        // Top page tabs
        if (lclick) {
            for (int t = 0; t < 3; ++t) {
                if (CheckCollisionPointRec(mouseVirt, {18.0f + t * 112.0f, 10.0f, 106.0f, 18.0f})) {
                    page = t;
                    return false;
                }
            }
        }

        if (page == 0) {
            // Select equipped slot or pack item
            if (lclick) {
                for (int k = 0; k < 4; ++k) {
                    if (CheckCollisionPointRec(mouseVirt, equipSlotRect(k))) {
                        int idx = build.worn(k);
                        if (idx >= 0) selectedItem = idx;
                        return false;
                    }
                }
                Rectangle pr = packRect();
                if (CheckCollisionPointRec(mouseVirt, pr)) {
                    int gx = int((mouseVirt.x - pr.x) / 16.0f);
                    int gy = int((mouseVirt.y - pr.y) / 16.0f);
                    for (int i = 0; i < int(build.items.size()); ++i) {
                        const auto& g = build.items[i];
                        if (g.equipped) continue;
                        if (gx >= g.x && gx < g.x + ITEM_W[g.kind] && gy >= g.y && gy < g.y + ITEM_H[g.kind]) {
                            if (selectedItem == i) {
                                // Second click equips/unequips!
                                if (build.equip(i, p.level)) {
                                    build.sync(p, camp.trainRanks);
                                    outMsg = std::string("Equipped ") + BuildSystem::baseName(build.items[i]);
                                    return true;
                                }
                            }
                            selectedItem = i;
                            return false;
                        }
                    }
                }
                // Equip / Salvage buttons on right panel
                if (CheckCollisionPointRec(mouseVirt, {202.0f, 152.0f, 76.0f, 16.0f}) && selectedItem >= 0) {
                    if (build.equip(selectedItem, p.level)) {
                        build.sync(p, camp.trainRanks);
                        outMsg = "Gear updated.";
                        return true;
                    } else {
                        outMsg = "Requirement not met or pack full.";
                    }
                }
                if (CheckCollisionPointRec(mouseVirt, {284.0f, 152.0f, 76.0f, 16.0f}) && selectedItem >= 0) {
                    if (build.salvage(selectedItem)) {
                        p.materials += 1;
                        selectedItem = build.worn(0);
                        outMsg = "Salvaged (+1 mat, gems returned).";
                        return true;
                    }
                }
                // Click crafting orbs (1..6)
                for (int o = 0; o < 6; ++o) {
                    Rectangle orRect{202.0f + (o % 2) * 130.0f, 178.0f + (o / 2) * 24.0f, 124.0f, 20.0f};
                    if (CheckCollisionPointRec(mouseVirt, orRect) && selectedItem >= 0) {
                        if (build.craft(selectedItem, o)) {
                            build.sync(p, camp.trainRanks);
                            outMsg = std::string("Applied Orb of ") + ORB_NAMES[o];
                            return true;
                        }
                    }
                }
            }
            if (salvageKey && selectedItem >= 0) {
                if (build.salvage(selectedItem)) {
                    p.materials += 1;
                    selectedItem = build.worn(0);
                    outMsg = "Salvaged item (+1 material).";
                    return true;
                }
            }
            if (numberKey >= 0 && numberKey < 6 && selectedItem >= 0) {
                if (build.craft(selectedItem, numberKey)) {
                    build.sync(p, camp.trainRanks);
                    outMsg = std::string("Applied Orb of ") + ORB_NAMES[numberKey];
                    return true;
                }
            }
        } else if (page == 1) {
            // Sockets & Links editor
            if (selectedItem < 0 || selectedItem >= int(build.items.size()) || build.items[selectedItem].kind >= 2) {
                int w = build.worn(0);
                if (w >= 0) selectedItem = w;
            }
            if ((lclick || rclick) && selectedItem >= 0 && build.items[selectedItem].kind < 2) {
                // Socket tiles
                for (int s = 0; s < 7; ++s) {
                    Rectangle sr{34.0f + s * 56.0f, 70.0f, 34.0f, 34.0f};
                    if (CheckCollisionPointRec(mouseVirt, sr)) {
                        if (rclick) {
                            if (build.socket(selectedItem, s, -1)) {
                                outMsg = "Removed gem to stock.";
                                return true;
                            }
                        } else if (selectedGem >= 0) {
                            if (build.socket(selectedItem, s, selectedGem)) {
                                outMsg = std::string("Socketed ") + GEM_NAMES[selectedGem];
                                return true;
                            } else {
                                outMsg = "Socket color mismatch or none in stock.";
                            }
                        }
                    }
                }
                // Loose gem palette
                if (lclick) {
                    for (int g = 0; g < 7; ++g) {
                        Rectangle gr{34.0f + g * 58.0f, 148.0f, 52.0f, 38.0f};
                        if (CheckCollisionPointRec(mouseVirt, gr)) {
                            selectedGem = g;
                            return false;
                        }
                    }
                }
            }
        } else if (page == 2 && lclick) {
            // Passive Skill Tree
            for (int n = 1; n < 7; ++n) {
                if (nearPt(mouseVirt, TREE_POS[n], 14.0f)) {
                    if (build.allocate(n, p.level)) {
                        build.sync(p, camp.trainRanks);
                        outMsg = std::string("Allocated ") + BuildSystem::NODE_NAMES[n];
                        return true;
                    }
                }
            }
        }
        return false;
    }

    void drawItemIcon(const Gear& g, Rectangle r) const {
        Color col = RARITY_COLORS[g.rarity];
        DrawRectangleRec(r, {0x24, 0x20, 0x2e, 240});
        DrawRectangleLinesEx(r, 1.0f, col);
        int cx = int(r.x + r.width / 2), cy = int(r.y + r.height / 2);
        if (g.kind == 0) {
            DrawLine(cx - 5, cy + 6, cx + 5, cy - 6, col);
            DrawLine(cx - 3, cy + 4, cx + 3, cy + 4, pal::gold);
        } else if (g.kind == 1) {
            DrawRectangle(cx - 6, cy - 6, 12, 12, pal::stoneA);
            DrawRectangleLines(cx - 6, cy - 6, 12, 12, col);
        } else if (g.kind == 2) {
            DrawCircleLines(cx, cy, 5.0f, col);
        } else {
            DrawRectangle(cx - 4, cy - 6, 8, 12, col);
        }
    }

    void draw(const BuildSystem& build, const PlayerStats& p, const CampaignState& camp, Vector2 mouseVirt) const {
        if (!open) return;
        DrawRectangle(0, 0, W, H, {14, 12, 20, 248});

        const char* tabs[3] = {"1. Pack & Craft", "2. Sockets & Gems", "3. Skill Tree"};
        for (int t = 0; t < 3; ++t) {
            Rectangle tr{18.0f + t * 112.0f, 10.0f, 106.0f, 18.0f};
            DrawRectangleRec(tr, page == t ? Color{0x36, 0x2c, 0x45, 255} : pal::uiInk);
            DrawRectangleLinesEx(tr, 1.0f, page == t ? pal::uiGoldLt : pal::uiBorder);
            DrawText(tabs[t], int(tr.x) + 6, int(tr.y) + 4, 10, page == t ? pal::gold : pal::boneDim);
        }
        DrawText("TAB Page   I/Esc Close", W - 134, 14, 9, pal::boneDim);

        if (page == 0) {
            // Equipped slots
            for (int k = 0; k < 4; ++k) {
                Rectangle r = equipSlotRect(k);
                DrawRectangleRec(r, pal::uiInk);
                DrawRectangleLinesEx(r, 1.0f, pal::uiBorder);
                DrawText(KIND_NAMES[k], int(r.x) + 4, int(r.y) + 2, 8, pal::boneDim);
                int idx = build.worn(k);
                if (idx >= 0) {
                    drawItemIcon(build.items[idx], {r.x + 4, r.y + 12, r.width - 8, r.height - 16});
                    if (selectedItem == idx) DrawRectangleLinesEx(r, 2.0f, pal::uiGoldLt);
                }
            }
            // Attributes summary
            DrawText(TextFormat("STR %d\nDEX %d\nINT %d",
                                build.attribute(0, p.level), build.attribute(1, p.level), build.attribute(2, p.level)),
                     112, 42, 10, pal::bone);
            DrawText(TextFormat("HP  %d\nATK %d\nDEF %d\nSPD %d", p.maxHp, p.atk, p.def, int(p.spd)),
                     112, 88, 10, pal::jade);

            // 10x6 grid pack
            Rectangle pr = packRect();
            DrawRectangleRec(pr, pal::uiInk);
            for (int y = 0; y < 6; ++y)
                for (int x = 0; x < 10; ++x)
                    DrawRectangleLines(int(pr.x) + x * 16, int(pr.y) + y * 16, 16, 16, {45, 42, 58, 255});

            for (int i = 0; i < int(build.items.size()); ++i) {
                const auto& g = build.items[i];
                if (g.equipped) continue;
                Rectangle ir{pr.x + g.x * 16.0f + 1, pr.y + g.y * 16.0f + 1, ITEM_W[g.kind] * 16.0f - 2, ITEM_H[g.kind] * 16.0f - 2};
                drawItemIcon(g, ir);
                if (selectedItem == i) DrawRectangleLinesEx(ir, 2.0f, pal::uiGoldLt);
            }

            // Right Panel: Selected Item Inspector + Live Compare + Crafting Orbs
            DrawRectangle(194, 38, 270, 214, pal::uiPanel);
            DrawRectangleLines(194, 38, 270, 214, pal::uiBorder);
            if (selectedItem >= 0 && selectedItem < int(build.items.size())) {
                const auto& g = build.items[selectedItem];
                auto cmp = build.compareItem(selectedItem, p.level, camp.trainRanks);
                DrawText(TextFormat("%s %s%s", RARITY_NAMES[g.rarity], BuildSystem::baseName(g), g.equipped ? " [WORN]" : ""),
                         202, 44, 11, RARITY_COLORS[g.rarity]);

                int iy = 60;
                DrawText(TextFormat("Implicit: +%d %s", (g.kind == 2 ? g.implicit * 3 : g.implicit), STAT_NAMES[std::array{1, 2, 0, 3}[g.kind]]),
                         202, iy, 9, pal::bone);
                iy += 11;
                for (const auto& a : g.affixes) {
                    DrawText(BuildSystem::affixText(a).c_str(), 202, iy, 9, pal::frost);
                    iy += 10;
                }
                if (cmp.reqNeed > 0) {
                    DrawText(TextFormat("Req: %s %d (You: %d)", ATTR_NAMES[cmp.reqAttr], cmp.reqNeed, cmp.reqHave),
                             202, 116, 9, cmp.canEquip ? pal::boneDim : pal::crimson);
                }
                // Live delta preview
                DrawText(TextFormat("If toggled: HP%+d  ATK%+d  DEF%+d  SPD%+d",
                                    cmp.deltaStats[0], cmp.deltaStats[1], cmp.deltaStats[2], cmp.deltaStats[3]),
                         202, 128, 9, pal::amber);
                if (!cmp.lostGems.empty()) {
                    std::string warn = "Unlinks: ";
                    for (size_t k = 0; k < std::min<size_t>(3, cmp.lostGems.size()); ++k) {
                        if (k) warn += ", ";
                        warn += cmp.lostGems[k];
                    }
                    DrawText(warn.c_str(), 202, 139, 9, pal::rust);
                }

                // Buttons
                DrawRectangle(202, 152, 76, 16, cmp.canEquip ? Color{54, 48, 66, 255} : pal::uiInk);
                DrawRectangleLines(202, 152, 76, 16, pal::gold);
                DrawText(g.equipped ? "Unequip" : "Equip", 218, 155, 9, cmp.canEquip ? pal::bone : pal::stoneA);

                DrawRectangle(284, 152, 76, 16, !g.equipped ? Color{54, 42, 46, 255} : pal::uiInk);
                DrawRectangleLines(284, 152, 76, 16, pal::rust);
                DrawText("Salvage (X)", 292, 155, 9, !g.equipped ? pal::bone : pal::stoneA);

                // Crafting Orbs
                for (int o = 0; o < 6; ++o) {
                    Rectangle orRect{202.0f + (o % 2) * 130.0f, 178.0f + (o / 2) * 24.0f, 124.0f, 20.0f};
                    bool ok = build.orbs[o] > 0 && !(o >= 4 && g.kind >= 2);
                    bool hov = CheckCollisionPointRec(mouseVirt, orRect);
                    DrawRectangleRec(orRect, hov && ok ? Color{60, 52, 74, 255} : pal::uiInk);
                    DrawRectangleLinesEx(orRect, 1.0f, ok ? pal::jade : pal::stoneDk);
                    DrawText(TextFormat("%d %s (%d)", o + 1, ORB_NAMES[o], build.orbs[o]),
                             int(orRect.x) + 4, int(orRect.y) + 2, 8, ok ? pal::bone : pal::stoneA);
                    DrawText(ORB_DESC[o], int(orRect.x) + 4, int(orRect.y) + 11, 7, pal::boneDim);
                }
            }
        } else if (page == 1) {
            DrawText("SOCKETS & LINKS  (Click gem below, click matching socket; Right-click to remove)", 20, 40, 9, pal::bone);
            int idx = (selectedItem >= 0 && selectedItem < int(build.items.size()) && build.items[selectedItem].kind < 2)
                ? selectedItem : build.worn(0);
            if (idx >= 0) {
                const auto& g = build.items[idx];
                DrawText(TextFormat("Editing: %s %s", RARITY_NAMES[g.rarity], BuildSystem::baseName(g)), 20, 54, 10, pal::gold);
                for (int s = 0; s < 7; ++s) {
                    Rectangle sr{34.0f + s * 56.0f, 70.0f, 34.0f, 34.0f};
                    DrawRectangleRec(sr, pal::uiPanel);
                    DrawRectangleLinesEx(sr, 2.0f, SOCKET_COLORS[g.colors[s]]);
                    if (g.gems[s] >= 0) {
                        DrawCircle(int(sr.x + 17), int(sr.y + 13), 8.0f, SOCKET_COLORS[GEM_COLORS[g.gems[s]]]);
                        DrawText(GEM_TAGS_SHORT[g.gems[s]], int(sr.x) + 10, int(sr.y) + 9, 9, pal::bone);
                        DrawText(GEM_NAMES[g.gems[s]], int(sr.x) - 2, int(sr.y) + 37, 8, pal::bone);
                    } else {
                        DrawText("Empty", int(sr.x) + 4, int(sr.y) + 12, 8, pal::stoneB);
                    }
                    if (s < 6 && (g.links & (1 << s))) {
                        DrawRectangle(int(sr.x) + 34, int(sr.y) + 14, 22, 6, pal::gold);
                    }
                }
            }
            DrawText("GEM STOCK (Click to pick):", 20, 130, 10, pal::gold);
            for (int g = 0; g < 7; ++g) {
                Rectangle gr{34.0f + g * 58.0f, 148.0f, 52.0f, 38.0f};
                bool sel = (selectedGem == g);
                DrawRectangleRec(gr, sel ? Color{56, 48, 70, 255} : pal::uiPanel);
                DrawRectangleLinesEx(gr, sel ? 2.0f : 1.0f, SOCKET_COLORS[GEM_COLORS[g]]);
                DrawText(GEM_TAGS_SHORT[g], int(gr.x) + 6, int(gr.y) + 5, 10, SOCKET_COLORS[GEM_COLORS[g]]);
                DrawText(TextFormat("x%d", build.looseGems[g]), int(gr.x) + 30, int(gr.y) + 5, 9, pal::bone);
                DrawText(GEM_NAMES[g], int(gr.x) + 3, int(gr.y) + 22, 7, pal::boneDim);
            }
            DrawText("Linked Support Gems visibly alter Cleave, Fireball, and Frost Nova.", 20, 210, 10, pal::jade);
        } else {
            // Dark-Gold Passive Skill Tree (Image 5 style!)
            DrawRectangle(20, 36, 440, 216, {0x10, 0x0e, 0x16, 255});
            DrawRectangleLines(20, 36, 440, 216, pal::uiBorder);
            int pts = build.points(p.level);
            DrawText(TextFormat("SKILL TREE  |  Available Points: %d", pts), 140, 44, 11, pts > 0 ? pal::uiGoldLt : pal::bone);

            for (auto [a, b] : BuildSystem::NODE_EDGES) {
                bool lit = (build.passiveMask & (1 << a)) && (build.passiveMask & (1 << b));
                DrawLineEx(TREE_POS[a], TREE_POS[b], lit ? 2.5f : 1.5f, lit ? pal::gold : pal::stoneDk);
            }
            for (int n = 0; n < 7; ++n) {
                bool owned = (build.passiveMask & (1 << n)) != 0;
                bool avail = !owned && build.adjacent(n) && pts > 0;
                Vector2 np = TREE_POS[n];
                drawDiamond(int(np.x), int(np.y), n == 0 ? 12 : 10,
                            owned ? Color{0x47, 0x36, 0x1e, 255} : pal::uiInk,
                            owned ? pal::uiGoldLt : avail ? pal::jade : pal::stoneA);
                DrawText(BuildSystem::NODE_NAMES[n], int(np.x) - 20, int(np.y) + 12, 8, owned ? pal::gold : pal::bone);
                if (nearPt(mouseVirt, np, 14.0f)) {
                    DrawRectangle(110, 224, 260, 22, pal::uiPanel);
                    DrawRectangleLines(110, 224, 260, 22, pal::gold);
                    DrawText(TextFormat("%s: %s", BuildSystem::NODE_NAMES[n], BuildSystem::NODE_DESC[n]), 118, 230, 9, pal::bone);
                }
            }
        }
    }
};

} // namespace hg
