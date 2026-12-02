#pragma once
// Non-modal NPC dialogue & village service panel.
// Supports speech reveal plus clickable/numbered service options (Rest, Train,
// Buy/Sell, Brew Flasks, Seal Turn-ins, Town Hall Donations, Dungeon Floor selection).

#include "art/Palette.hpp"
#include "audio/Synth.hpp"
#include "entity/Npc.hpp"
#include "game/Build.hpp"
#include "game/Campaign.hpp"

namespace hg {

struct ServiceChoice {
    std::string label;
    bool enabled = true;
};

struct DialogueBox {
    bool open = false;
    bool isGateMenu = false;
    int npcIndex = -1;
    size_t lineIndex = 0;
    float revealChars = 0.0f;
    static constexpr float CHARS_PER_SEC = 85.0f;
    static constexpr float MAX_TALK_DIST = 42.0f;

    void startNpc(int idx) {
        open = true;
        isGateMenu = false;
        npcIndex = idx;
        lineIndex = 0;
        revealChars = 0.0f;
    }

    void startGate() {
        open = true;
        isGateMenu = true;
        npcIndex = -1;
    }

    void close() {
        open = false;
        isGateMenu = false;
        npcIndex = -1;
        lineIndex = 0;
        revealChars = 0.0f;
    }

    std::array<ServiceChoice, 4> serviceChoices(const Npc& npc, const PlayerStats& p, const CampaignState& c) const {
        std::array<ServiceChoice, 4> ch{};
        switch (npc.roleId) {
            case NpcRoleId::Odile:
                ch[0] = {"Rest at Inn (Full HP & refill flasks)", true};
                ch[1] = {TextFormat("Courtyard Train HP (%d->%d) | %d coins", p.maxHp, p.maxHp + 6, c.trainCost(0)), p.coins >= c.trainCost(0)};
                ch[2] = {TextFormat("Courtyard Train SPD (%d->%d) | %d mat", int(p.spd), int(p.spd) + 4, c.trainCost(3)), p.materials >= c.trainCost(3)};
                break;
            case NpcRoleId::Hilda:
                ch[0] = {"Warm Hearth Loaf (+12 HP, free today)", !c.bakeryFreeMealUsed && p.hp < p.maxHp};
                ch[1] = {TextFormat("Buy Travel Rations (+15 HP) | %d coins", c.price(4)), p.coins >= c.price(4) && p.hp < p.maxHp};
                break;
            case NpcRoleId::Garrick:
                ch[0] = {TextFormat("Temper Weapon (+1 ATK) | %d coins", c.trainCost(1)), p.coins >= c.trainCost(1)};
                ch[1] = {TextFormat("Harden Mail (+1 DEF) | %d mat", c.trainCost(2)), p.materials >= c.trainCost(2)};
                ch[2] = {TextFormat("Forge Rare Blade | %d coins, 4 mat", c.price(22)), p.coins >= c.price(22) && p.materials >= 4};
                break;
            case NpcRoleId::Cora:
                ch[0] = {TextFormat("Sell 1 Material (+%d coins)", 4 + c.affinity[3] / 25), p.materials >= 1};
                ch[1] = {TextFormat("Buy Alchemy Orb | %d coins", c.price(12)), p.coins >= c.price(12)};
                ch[2] = {TextFormat("Buy Fusing Orb | %d coins", c.price(9)), p.coins >= c.price(9)};
                ch[3] = {TextFormat("Buy Magic Gear | %d coins", c.price(14)), p.coins >= c.price(14)};
                break;
            case NpcRoleId::Vespera:
                ch[0] = {"Brew +1 Max Flask (2 Silverleaf Herbs)", p.herbs >= 2 && p.maxFlasks < 5};
                ch[1] = {TextFormat("Refill All Flasks | %d coins", c.price(5)), p.coins >= c.price(5) && p.flasks < p.maxFlasks};
                ch[2] = {TextFormat("Buy Chromatic Orb | %d coins", c.price(10)), p.coins >= c.price(10)};
                break;
            case NpcRoleId::Thorne:
                ch[0] = {"Turn in 2 Shade Seals (+18 coins, +15 XP, Chaos Orb)", p.seals >= 2};
                ch[1] = {TextFormat("Drill Footwork (+1 SPD) | %d coins", c.price(10)), p.coins >= c.price(10)};
                break;
            case NpcRoleId::Aldous:
                ch[0] = {"Invest in Frontier (10 coins, 3 mat -> +Prosperity)", c.townProsperity < 4 && p.coins >= 10 && p.materials >= 3};
                break;
            case NpcRoleId::Tobias:
                if (!c.millRestored) {
                    ch[0] = {"Deliver 3 Herbs to mend weir bearings (+20 coins, restores Mill!)", p.herbs >= 3};
                }
                break;
        }
        return ch;
    }

    bool applyService(int optIdx, const Npc& npc, PlayerStats& p, CampaignState& c, BuildSystem& b, SynthAudio& audio, std::string& outMsg) {
        auto ch = serviceChoices(npc, p, c);
        if (optIdx < 0 || optIdx >= 4 || ch[optIdx].label.empty() || !ch[optIdx].enabled) return false;

        switch (npc.roleId) {
            case NpcRoleId::Odile:
                if (optIdx == 0) {
                    p.hp = p.maxHp;
                    p.flasks = p.maxFlasks;
                    outMsg = "Rested at The Tallow Bed. HP and flasks restored.";
                } else if (optIdx == 1) {
                    p.coins -= c.trainCost(0); ++c.trainRanks[0]; p.hp += 6;
                    outMsg = "Trained vitality (+6 Max HP).";
                } else {
                    p.materials -= c.trainCost(3); ++c.trainRanks[3];
                    outMsg = "Trained stride (+4 SPD).";
                }
                break;
            case NpcRoleId::Hilda:
                if (optIdx == 0) {
                    c.bakeryFreeMealUsed = true;
                    p.hp = std::min(p.maxHp, p.hp + 12);
                    outMsg = "Shared a fresh loaf (+12 HP).";
                } else {
                    p.coins -= c.price(4);
                    p.hp = std::min(p.maxHp, p.hp + 15);
                    outMsg = "Bought warm travel rations (+15 HP).";
                }
                break;
            case NpcRoleId::Garrick:
                if (optIdx == 0) {
                    p.coins -= c.trainCost(1); ++c.trainRanks[1];
                    outMsg = "Garrick tempered your edge (+1 ATK).";
                } else if (optIdx == 1) {
                    p.materials -= c.trainCost(2); ++c.trainRanks[2];
                    outMsg = "Garrick reinforced your mail (+1 DEF).";
                } else {
                    Gear g = b.generate(2, 0);
                    if (!b.take(g)) { outMsg = "Pack is full!"; return false; }
                    p.coins -= c.price(22); p.materials -= 4;
                    outMsg = std::string("Forged Rare ") + BuildSystem::baseName(g) + "!";
                }
                c.affinity[2] = std::min(100, c.affinity[2] + 15);
                break;
            case NpcRoleId::Cora:
                if (optIdx == 0) {
                    --p.materials; p.coins += 4 + c.affinity[3] / 25;
                    outMsg = "Sold 1 material.";
                } else if (optIdx == 1) {
                    p.coins -= c.price(12); ++b.orbs[2];
                    outMsg = "Purchased Orb of Alchemy.";
                } else if (optIdx == 2) {
                    p.coins -= c.price(9); ++b.orbs[5];
                    outMsg = "Purchased Orb of Fusing.";
                } else {
                    Gear g = b.generate(1);
                    if (!b.take(g)) { outMsg = "Pack is full!"; return false; }
                    p.coins -= c.price(14);
                    outMsg = std::string("Bought Magic ") + BuildSystem::baseName(g);
                }
                c.affinity[3] = std::min(100, c.affinity[3] + 10);
                break;
            case NpcRoleId::Vespera:
                if (optIdx == 0) {
                    p.herbs -= 2; ++p.maxFlasks; p.flasks = p.maxFlasks;
                    outMsg = "Brewed a deeper satchel (+1 Max Flask)!";
                } else if (optIdx == 1) {
                    p.coins -= c.price(5); p.flasks = p.maxFlasks;
                    outMsg = "Flasks refilled.";
                } else {
                    p.coins -= c.price(10); ++b.orbs[4];
                    outMsg = "Purchased Chromatic Orb.";
                }
                c.affinity[4] = std::min(100, c.affinity[4] + 15);
                break;
            case NpcRoleId::Thorne:
                if (optIdx == 0) {
                    p.seals -= 2; p.coins += 18; p.gainXp(15); ++b.orbs[3];
                    c.affinity[5] = std::min(100, c.affinity[5] + 25);
                    outMsg = "Bounty paid: +18g, +15 XP, Chaos Orb!";
                } else {
                    p.coins -= c.price(10); ++c.trainRanks[3];
                    outMsg = "Watch drill complete (+4 SPD).";
                }
                break;
            case NpcRoleId::Aldous:
                p.coins -= 10; p.materials -= 3; ++c.townProsperity;
                p.gainXp(10); c.affinity[6] += 25;
                outMsg = TextFormat("Wendmere grows stronger! (Prosperity %d/4, Merchant discount up)", c.townProsperity);
                break;
            case NpcRoleId::Tobias:
                p.herbs -= 3; c.millRestored = true; c.jamCleared = true;
                p.coins += 20; p.gainXp(14);
                outMsg = "Wend Mill turns again! Flour carts bound for Wendmere!";
                audio.play(Cue::QuestDone);
                return true;
        }
        audio.play(Cue::Craft);
        return true;
    }

    // Returns true if dialogue consumed an E/click advance
    bool update(float dt, Vector2 heroPos, Vector2 gatePos, const std::vector<Npc>& npcs,
                bool advancePressed, int choiceKey, Vector2 mouseVirt, bool lclick,
                PlayerStats& p, CampaignState& c, BuildSystem& b, SynthAudio& audio,
                std::string& outToast, int& outEnterFloor) {
        outEnterFloor = 0;
        if (!open) return false;

        if (isGateMenu) {
            if (!nearPt(heroPos, gatePos, 56.0f)) { close(); return false; }
            int clicked = -1;
            if (choiceKey >= 0 && choiceKey < 4) clicked = choiceKey;
            if (lclick) {
                for (int i = 0; i < 4; ++i) {
                    if (CheckCollisionPointRec(mouseVirt, {52.0f, float(H - 64 + i * 13), 376.0f, 12.0f})) clicked = i;
                }
            }
            if (clicked >= 0 && clicked < 3 && clicked + 1 <= c.unlockedFloor) {
                c.selectedFloor = clicked + 1;
                outEnterFloor = c.selectedFloor;
                close();
                return true;
            }
            if (clicked == 3 && c.wardenDefeated) {
                c.surveyActive = !c.surveyActive;
                if (c.surveyActive && c.surveyMod == 0) c.surveyMod = b.roll(1, 2);
                outToast = c.surveyActive
                    ? TextFormat("Survey Mode ON (%s foes, 2x drops)", c.surveyMod == 1 ? "Swift" : "Armored")
                    : "Survey Mode OFF";
                return true;
            }
            return false;
        }

        if (npcIndex < 0 || npcIndex >= int(npcs.size())) { close(); return false; }
        const Npc& speaker = npcs[npcIndex];
        if (!nearPt(heroPos, speaker.pos, MAX_TALK_DIST)) { close(); return false; }

        const std::string& full = speaker.lines[lineIndex];
        revealChars = std::min(float(full.size()), revealChars + CHARS_PER_SEC * dt);

        // Check service button clicks / 1-4 keys
        int svcOpt = choiceKey;
        if (lclick) {
            for (int i = 0; i < 4; ++i) {
                if (CheckCollisionPointRec(mouseVirt, {50.0f, float(H - 42 + i * 10), 380.0f, 10.0f})) {
                    svcOpt = i;
                }
            }
        }
        if (svcOpt >= 0 && svcOpt < 4) {
            std::string msg;
            if (applyService(svcOpt, speaker, p, c, b, audio, msg)) {
                outToast = msg;
                return true;
            }
        }

        if (advancePressed) {
            if (revealChars < float(full.size()) - 0.5f) {
                revealChars = float(full.size());
            } else if (lineIndex + 1 < speaker.lines.size()) {
                ++lineIndex;
                revealChars = 0.0f;
            } else {
                close();
            }
            return true;
        }
        return false;
    }

    void draw(const std::vector<Npc>& npcs, const PlayerStats& p, const CampaignState& c, Vector2 mouseVirt) const {
        if (!open) return;

        const int bx = 42, by = H - 96, bw = W - 84, bh = 88;
        DrawRectangle(bx, by, bw, bh, pal::uiInk);
        DrawRectangleLines(bx, by, bw, bh, pal::uiGoldLt);

        if (isGateMenu) {
            DrawText("THE HOLLOW GATE - Select Expedition Floor", bx + 10, by + 6, 10, pal::gold);
            const char* flNames[3] = {
                "1  Floor 1: Forgotten Ruins (Torchlit Watch Post)",
                "2  Floor 2: The Hollow Depths (Royal Survey Vaults)",
                "3  Floor 3: The Sealed Chamber (The Royal Warden)"
            };
            for (int i = 0; i < 3; ++i) {
                bool unl = (i + 1 <= c.unlockedFloor);
                Rectangle r{float(bx + 8), float(by + 22 + i * 13), float(bw - 16), 12.0f};
                if (unl && CheckCollisionPointRec(mouseVirt, r)) DrawRectangleRec(r, {55, 48, 68, 220});
                DrawText(flNames[i], int(r.x) + 4, int(r.y) + 1, 10, unl ? pal::bone : pal::stoneA);
            }
            if (c.wardenDefeated) {
                DrawText(TextFormat("4  Toggle Survey Challenge: %s", c.surveyActive ? "ON (2x Drops)" : "OFF"),
                         bx + 12, by + 63, 10, pal::jade);
            }
            DrawText("1-3 / Click: Descend    E / Esc: Leave", bx + 10, by + bh - 12, 8, pal::jade);
            return;
        }

        if (npcIndex < 0 || npcIndex >= int(npcs.size())) return;
        const Npc& speaker = npcs[npcIndex];
        const std::string& full = speaker.lines[lineIndex];
        std::string shown = full.substr(0, size_t(std::clamp(int(revealChars), 0, int(full.size()))));

        std::string header = speaker.name + "  -  " + speaker.role;
        int hw = MeasureText(header.c_str(), 10);
        DrawRectangle(bx + 8, by - 9, hw + 10, 14, pal::uiInk);
        DrawRectangleLines(bx + 8, by - 9, hw + 10, 14, pal::uiBorder);
        DrawText(header.c_str(), bx + 13, by - 7, 10, pal::gold);

        // Word wrap up to 2 lines
        const int maxLineW = bw - 20;
        std::string line1 = shown, line2;
        if (MeasureText(line1.c_str(), 10) > maxLineW) {
            size_t split = line1.size();
            while (split > 0 && MeasureText(line1.substr(0, split).c_str(), 10) > maxLineW) --split;
            size_t sp = line1.rfind(' ', split);
            if (sp != std::string::npos && sp > 10) split = sp;
            line2 = line1.substr(split);
            if (!line2.empty() && line2[0] == ' ') line2.erase(0, 1);
            line1 = line1.substr(0, split);
        }
        DrawText(line1.c_str(), bx + 10, by + 8, 10, pal::bone);
        if (!line2.empty()) DrawText(line2.c_str(), bx + 10, by + 20, 10, pal::bone);

        // Service options below speech
        auto ch = serviceChoices(speaker, p, c);
        for (int i = 0; i < 4; ++i) {
            if (ch[i].label.empty()) continue;
            Rectangle r{float(bx + 8), float(by + 36 + i * 10), float(bw - 16), 10.0f};
            if (ch[i].enabled && CheckCollisionPointRec(mouseVirt, r)) DrawRectangleRec(r, {55, 48, 68, 220});
            DrawText(TextFormat("%d  %s", i + 1, ch[i].label.c_str()), int(r.x) + 4, int(r.y), 9,
                     ch[i].enabled ? pal::amber : pal::stoneA);
        }

        const char* hint = (lineIndex + 1 < speaker.lines.size()) ? "E: Next Line" : "E: Close";
        DrawText(hint, bx + bw - MeasureText(hint, 8) - 8, by + bh - 11, 8, pal::jade);
    }
};

} // namespace hg
