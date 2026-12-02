// Main entry point for The Hollow Gate.
// Integrates the Intro storyboard, seamless Frontier exploration & mill story,
// 3-floor Dungeon expeditions & Boss encounters, PoE build/inventory/passive UI,
// Frontier Map (Tab), Save/Load with v1-v3 migration, and --script autotest harness.

#include "art/MonsterArt.hpp"
#include "audio/Synth.hpp"
#include "core/Capture.hpp"
#include "core/Input.hpp"
#include "core/Save.hpp"
#include "core/Script.hpp"
#include "entity/Hero.hpp"
#include "game/Campaign.hpp"
#include "game/Combat.hpp"
#include "ui/Dialogue.hpp"
#include "ui/Hud.hpp"
#include "ui/InventoryUI.hpp"
#include "ui/WorldMapUI.hpp"
#include "world/Camera.hpp"
#include "world/Dungeon.hpp"
#include "world/Nav.hpp"
#include "world/Occlusion.hpp"
#include <cstring>
#include <filesystem>

using namespace hg;

namespace {

void drawCrest(int x, int y, int s) {
    DrawRectangle(x, y, 11 * s, 8 * s, pal::gold);
    DrawRectangle(x + s, y + 8 * s, 9 * s, 2 * s, pal::gold);
    DrawRectangle(x + 3 * s, y + 10 * s, 5 * s, 2 * s, pal::gold);
    DrawRectangle(x + s, y + s, 9 * s, 6 * s, pal::uiInk);
    for (int i = 0; i < 3; ++i) {
        DrawRectangle(x + (2 + i * 3) * s, y + (i == 1 ? 2 : 3) * s, s, 3 * s, pal::gold);
    }
    DrawRectangle(x + 2 * s, y + 5 * s, 7 * s, s, pal::gold);
}

void drawIntroCard(int card, float t, const HeroAtlas& heroAtlas) {
    ClearBackground({0x14, 0x15, 0x1d, 255});
    DrawRectangle(0, 0, W, 152, {0x1b, 0x1e, 0x2b, 255});
    DrawRectangle(0, 132, W, 20, {0x2b, 0x28, 0x34, 255});
    DrawRectangle(0, 152, W, 118, {0x16, 0x15, 0x1e, 255});

    if (card == 0) {
        DrawRectangle(188, 30, 104, 108, pal::outline);
        DrawRectangle(190, 32, 100, 104, pal::bone);
        DrawRectangle(190, 32, 100, 6, pal::boneDim);
        DrawRectangle(190, 130, 100, 6, pal::boneDim);
        for (int row = 0; row < 4; ++row) DrawRectangle(202, 46 + row * 9, 76 - (row == 3 ? 24 : 0), 2, pal::woodMid);
        DrawCircle(240, 100, 16, pal::crimson);
        drawCrest(229, 89, 2);
    } else if (card == 1) {
        for (int i = 0; i < 6; ++i) {
            int px = 30 + i * 78;
            DrawTriangle({float(px), 96}, {float(px - 16), 152}, {float(px + 16), 152}, pal::leafDeep);
        }
        DrawRectangle(0, 144, W, 12, pal::dirtDk);
        DrawRectangle(314, 120, 48, 32, pal::outline);
        DrawRectangle(316, 122, 44, 30, pal::plasterWm);
        DrawTriangle({310, 122}, {366, 122}, {338, 102}, pal::slateRoof);
        DrawRectangle(324, 130, 10, 8, pal::amber);
        DrawRectangle(342, 130, 10, 8, pal::amber);

        Hero preview;
        preview.pos = {130.0f + std::min(t * 16.0f, 60.0f), 152.0f};
        preview.facing = Dir::E;
        preview.anim = (t < 3.6f) ? HeroAnim::Walk : HeroAnim::Idle;
        preview.walkFrame = int(t * 7.0f) % 6;
        preview.resetSash();
        preview.draw(heroAtlas);
    } else {
        float pulse = 0.5f + 0.5f * std::sin(t * 3.0f);
        DrawRectangle(290, 110, 84, 42, pal::stoneDk);
        DrawEllipse(332, 124, 18, 28, pal::violetDk);
        DrawEllipse(332, 124, 11, 21, {uint8_t(120 + 60 * pulse), 0x5c, 0xd4, 255});
        DrawEllipse(332, 124, 6, 14, pal::uiInk);
    }

    static constexpr const char* titles[3] = {
        "THE BANISHMENT WRIT",
        "THE EASTERN ROAD",
        "THE HOLLOW GATE"
    };
    static constexpr const char* lines[3] = {
        "A royal crest seals your exile. Only the frontier will take you.",
        "Through rain and dusk, Wendmere keeps one lantern burning at the Tallow Bed.",
        "Beyond the river, the Hollow Gate is waking."
    };

    DrawText(titles[card], 22, 174, 16, pal::gold);
    DrawText(lines[card], 22, 200, 10, pal::bone);
    DrawText("E / Enter / Click: Continue     Esc: Skip", 22, 244, 10, pal::jade);
}

void drawEndingScreen(float clock) {
    ClearBackground({0x1b, 0x22, 0x33, 255});
    // Dawn sky gradient bands
    DrawRectangle(0, 0, W, 60, {0x2a, 0x35, 0x4d, 255});
    DrawRectangle(0, 60, W, 55, {0x4c, 0x4a, 0x62, 255});
    DrawRectangle(0, 115, W, 45, {0xa8, 0x73, 0x58, 255});
    DrawCircle(355, 138, 24.0f + std::sin(clock * 2.0f) * 1.5f, pal::amber);
    DrawRectangle(0, 155, W, 115, pal::uiInk);

    drawCrest(36, 44, 3);
    DrawText("THE CROWN'S ENGINE", 88, 46, 20, pal::gold);
    DrawText("Your exile writ and the subterranean gate engine bear the exact same royal seal.", 36, 174, 10, pal::bone);
    DrawText("You pull the keystone. The rift collapses, and dawn breaks over Wendmere.", 36, 192, 10, pal::bone);
    DrawText("Survey Challenges are now unlocked at The Hollow Gate.", 36, 212, 10, pal::jade);
    DrawText("Press E / Enter / Esc to return to Wendmere", 36, 242, 10, pal::amber);
}

void drawJournalOverlay(const CampaignState& camp, const PlayerStats& stats) {
    DrawRectangle(0, 0, W, H, {14, 12, 20, 236});
    DrawRectangle(24, 18, W - 48, H - 36, pal::uiPanel);
    DrawRectangleLines(24, 18, W - 48, H - 36, pal::uiGoldLt);
    DrawText("FRONTIER JOURNAL", 38, 28, 16, pal::gold);
    DrawText(camp.activeGoalText().c_str(), 38, 52, 10, pal::jade);

    struct Row { const char* label; bool done; const char* detail; };
    std::array<Row, 7> rows{{
        {"River Herbs & Weir", camp.jamCleared, "Gather 3 Silverleaf herbs & clear jammed mill wheel"},
        {"Missing Royal Courier", camp.courierFound, "Search NE Greyneedle Ridge for courier & Support Gem"},
        {"Upstream Sluice", camp.sluiceOpened, "Use Courier Key at NW ridge sluice to flush mill"},
        {"Wend Mill & Bakery", camp.millRestored, "Restores turning wheel, flour carts, & Baker Hilda"},
        {"Royal Survey Stone", camp.surveyRead, "Read stone near Mill -> unlocks Floor 2 shortcut"},
        {"Greyneedle Colossus", camp.ridgeBossDefeated, "Defeat the Briarhollow Colossus by Watchtower"},
        {"The Hollow Gate", camp.wardenDefeated, TextFormat("Floors unlocked: %d/3 | Shades sealed: %d", camp.unlockedFloor, stats.seals)}
    }};

    for (int i = 0; i < 7; ++i) {
        int y = 74 + i * 22;
        DrawRectangle(38, y + 2, 8, 8, rows[i].done ? pal::jade : pal::stoneDk);
        DrawText(rows[i].label, 54, y, 10, rows[i].done ? pal::gold : pal::bone);
        DrawText(rows[i].detail, 178, y + 1, 8, pal::boneDim);
    }
    DrawText("J / Esc: Close   |   F5: Save   F9: Load", 38, H - 34, 10, pal::amber);
}

} // namespace

int main(int argc, char** argv) {
    std::string scriptPath;
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::strcmp(argv[i], "--script") == 0) scriptPath = argv[i + 1];
    }

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1440, 810, "The Hollow Gate");
    if (!IsWindowReady()) return 1;
    SetWindowMinSize(W, H);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    ChangeDirectory(GetApplicationDirectory());

    RenderTexture2D canvas = LoadRenderTexture(W, H);
    if (canvas.id == 0) { CloseWindow(); return 2; }
    SetTextureFilter(canvas.texture, TEXTURE_FILTER_POINT);

    HeroAtlas heroAtlas;
    heroAtlas.build();
    MonsterAtlas monsterAtlas;
    monsterAtlas.build();

    WorldMap world;
    world.init();
    DungeonFloor dungeon;
    SynthAudio audio;
    audio.init();

    ScriptRunner script;
    if (!scriptPath.empty() && !script.load(scriptPath)) {
        script.active = true;
        script.recordExpect(false, "Failed to open script: " + scriptPath);
        script.writeLogAndFinish();
    }
    if (script.active) SetTargetFPS(0);

    const std::filesystem::path savePath = std::filesystem::path(GetApplicationDirectory()) / "hollow_gate.sav";

    GameState state = GameState::Intro;
    int introCard = 0;
    float introClock = 0.0f;

    PlayerStats stats;
    BuildSystem build;
    CampaignState camp;
    CombatWorld combat;

    Hero hero;
    hero.pos = {664.0f, 780.0f};
    hero.facing = Dir::S;
    hero.resetSash();
    build.sync(stats, camp.trainRanks);
    stats.hp = stats.maxHp;

    world.syncWorldFlags(camp.millRestored, camp.sluiceOpened, camp.watchFireLit, camp.surveyRead, camp.courierFound);
    combat.populateFrontier(camp.millRestored, camp.ridgeBossDefeated);

    GameCamera cam;
    cam.setBounds(float(MAP_W), float(MAP_H));
    cam.snapTo(hero.pos);

    NavRoute route;
    DialogueBox dialogue;
    InventoryUI invUI;
    WorldMapUI mapUI;
    HudState hud;
    bool journalOpen = false;
    bool debugOverlay = false;
    bool heroOccluded = false;
    float worldClock = 0.0f;
    double accumulator = 0.0;

    auto enterDungeonFloor = [&](int floorNum) {
        state = GameState::Dungeon;
        dungeon.build(floorNum, camp.surveyRead);
        if (floorNum == 2 && camp.surveyRead) camp.floor2ShortcutOpened = true;
        hero.pos = dungeon.spawnPos;
        hero.facing = Dir::E;
        hero.resetSash();
        route.clear();
        dialogue.close();
        invUI.open = false;
        mapUI.open = false;
        journalOpen = false;
        combat.populateDungeon(floorNum, camp.surveyActive, camp.surveyMod);
        cam.setBounds(float(dungeon.w), float(dungeon.h));
        cam.snapTo(hero.pos);
        hud.updateRegion(dungeon.name(), 0.0f);
        hud.notify(dungeon.subtitle(), 3.2f);
    };

    auto returnToFrontier = [&](Vector2 spawnAt, const char* msg) {
        state = GameState::Explore;
        hero.pos = spawnAt;
        hero.revive();
        route.clear();
        dialogue.close();
        world.syncWorldFlags(camp.millRestored, camp.sluiceOpened, camp.watchFireLit, camp.surveyRead, camp.courierFound);
        combat.populateFrontier(camp.millRestored, camp.ridgeBossDefeated);
        cam.setBounds(float(MAP_W), float(MAP_H));
        cam.snapTo(hero.pos);
        if (msg) hud.notify(msg);
    };

    while (!WindowShouldClose() && !(script.active && script.finished)) {
        int sw = GetScreenWidth(), sh = GetScreenHeight();
        int scale = computeScale(sw, sh);
        Rectangle dst = computeDstRect(sw, sh);

        int stepsToRun = 0;
        if (script.active) {
            stepsToRun = 1;
        } else {
            double frameDt = std::min(double(GetFrameTime()), 0.1);
            accumulator += frameDt;
            while (accumulator >= FIXED_DT && stepsToRun < 4) {
                accumulator -= FIXED_DT;
                ++stepsToRun;
            }
        }

        std::string shotToSave;
        for (int s = 0; s < stepsToRun; ++s) {
            if (script.active && script.finished) break;

            bool hasNearE = false;
            Vector2 nearEPos{};
            if (!combat.enemies.empty()) {
                float bestD2 = 1e12f;
                for (const auto& e : combat.enemies) {
                    float d2 = distSq(hero.pos, e.pos);
                    if (d2 < bestD2) { bestD2 = d2; nearEPos = e.pos; hasNearE = true; }
                }
            }
            ScriptSnapshot snap{
                hero.pos, dialogue.open, heroOccluded,
                camp.millRestored, world.bakeryOpen, camp.wardenDefeated,
                (state == GameState::Dungeon) ? dungeon.floor : 0,
                int(combat.enemies.size()), hasNearE, nearEPos, state
            };

            InputFrame in = script.active
                ? script.step(snap, cam, dst, scale)
                : gatherHardwareInput(dst, scale);

            if (script.active && !script.pendingShotName.empty()) shotToSave = script.pendingShotName;
            if (in.shot) shotToSave = timestampShotName();
            if (in.mute) audio.toggleMute();
            if (in.debug) debugOverlay = !debugOverlay;

            worldClock += FIXED_DT;

            if (state == GameState::Intro) {
                introClock += FIXED_DT;
                if (in.esc) {
                    state = GameState::Explore;
                    audio.play(Cue::Click);
                } else if (in.use || in.advance || in.lclick) {
                    audio.play(Cue::Click);
                    if (introCard < 2) { ++introCard; introClock = 0.0f; }
                    else state = GameState::Explore;
                }
                continue;
            }

            if (state == GameState::Ending) {
                if (in.use || in.advance || in.esc || in.lclick) {
                    returnToFrontier({664.0f, 780.0f}, "Welcome home to Wendmere.");
                    stats.hp = stats.maxHp;
                }
                continue;
            }

            // Save (F5) and Load (F9)
            if (in.save) {
                if (state == GameState::Explore) {
                    bool ok = SaveSystem::write(savePath, stats, camp, build, hero.pos);
                    hud.notify(ok ? "Campaign saved (hollow_gate.sav)." : "Could not write save!");
                    audio.play(Cue::Click);
                } else {
                    hud.notify("Return to the frontier (T) before saving.");
                }
            }
            if (in.load) {
                bool migrated = false;
                if (SaveSystem::load(savePath, stats, camp, build, hero.pos, migrated)) {
                    returnToFrontier(hero.pos, migrated ? "Legacy save migrated & loaded!" : "Save loaded.");
                    invUI.open = false;
                    journalOpen = false;
                    mapUI.open = false;
                    audio.play(Cue::Click);
                } else {
                    hud.notify("No valid save found.");
                }
            }

            // UI modal toggles (Pack I, Journal J, Frontier Map Tab)
            if (in.pack) {
                invUI.open = !invUI.open;
                journalOpen = false;
                mapUI.open = false;
                audio.play(Cue::Click);
            }
            if (in.journal) {
                journalOpen = !journalOpen;
                invUI.open = false;
                mapUI.open = false;
                audio.play(Cue::Click);
            }
            if (in.tab && !invUI.open) {
                mapUI.open = !mapUI.open;
                journalOpen = false;
                audio.play(Cue::Click);
            }
            if ((invUI.open || journalOpen || mapUI.open) && in.esc) {
                invUI.open = journalOpen = mapUI.open = false;
                continue;
            }

            if (invUI.open) {
                std::string msg;
                if (invUI.update(build, stats, camp, in.mouseVirt, in.lclick, in.rclick,
                                 in.tab, in.salvage, in.choice, msg)) {
                    audio.play(Cue::Craft);
                }
                if (!msg.empty()) hud.notify(msg);
                continue;
            }
            if (journalOpen || mapUI.open) continue;

            // Active skill switching (1..3) when dialogue isn't open
            if (!dialogue.open && in.choice >= 0 && in.choice < 3) {
                build.chosenSkill = in.choice;
                audio.play(Cue::Click);
            }

            // Healing flask (Q)
            if (in.drink && stats.flasks > 0 && stats.hp < stats.maxHp) {
                --stats.flasks;
                stats.hp = std::min(stats.maxHp, stats.hp + std::max(14, stats.maxHp / 2));
                combat.addFloatText(hero.pos, "+HP", pal::jade);
                audio.play(Cue::Loot);
            }

            // Recall to Inn (T) from Dungeon
            if (state == GameState::Dungeon && in.recall) {
                stats.hp = stats.maxHp;
                returnToFrontier({664.0f, 780.0f}, "Recalled to The Tallow Bed.");
                continue;
            }

            CastProfile cast = build.resolve(stats.atk);
            bool inDungeon = (state == GameState::Dungeon);
            if (route.markerTimer > 0.0f) route.markerTimer = std::max(0.0f, route.markerTimer - FIXED_DT);

            // Dialogue / Gate UI
            if (dialogue.open) {
                std::string dMsg;
                int enterFloor = 0;
                bool adv = in.use || in.advance || (in.lclick && in.mouseVirt.y >= H - 96);
                if (dialogue.update(FIXED_DT, hero.pos, {2400.0f, 898.0f}, world.npcs,
                                    adv, in.choice, in.mouseVirt, in.lclick,
                                    stats, camp, build, audio, dMsg, enterFloor)) {
                    audio.play(Cue::Talk);
                    build.sync(stats, camp.trainRanks);
                    world.syncWorldFlags(camp.millRestored, camp.sluiceOpened, camp.watchFireLit, camp.surveyRead, camp.courierFound);
                }
                if (!dMsg.empty()) hud.notify(dMsg, 3.4f);
                if (enterFloor > 0) { enterDungeonFloor(enterFloor); continue; }
            }

            // World & NPC interactions with E
            if (!dialogue.open && in.use) {
                if (inDungeon) {
                    if (nearPt(hero.pos, dungeon.spawnPos, 28.0f)) {
                        stats.hp = stats.maxHp;
                        returnToFrontier({2355.0f, 898.0f}, "Returned to The Hollow Gate.");
                        continue;
                    }
                    if (dungeon.floor == 2 && !dungeon.secretChestLooted && nearPt(hero.pos, dungeon.secretChest, 28.0f)) {
                        dungeon.secretChestLooted = true;
                        hero.startInteract({0, -1});
                        Gear reward = build.generate(3);
                        build.take(reward);
                        build.orbs[2] += 2;
                        hud.notify(std::string("Royal Cache: ") + BuildSystem::baseName(reward) + " & 2 Alchemy Orbs!", 3.6f);
                        audio.play(Cue::QuestDone);
                    }
                    if (dungeon.cleared && dungeon.floor < 3 && nearPt(hero.pos, dungeon.exitPortal, 28.0f)) {
                        enterDungeonFloor(dungeon.floor + 1);
                        continue;
                    }
                    if (dungeon.floor == 3 && dungeon.cleared && nearPt(hero.pos, dungeon.bossEngine, 48.0f)) {
                        camp.wardenDefeated = true;
                        state = GameState::Ending;
                        audio.play(Cue::QuestDone);
                        continue;
                    }
                } else {
                    // Check Hollow Gate
                    if (nearPt(hero.pos, {2400.0f, 898.0f}, 44.0f)) {
                        dialogue.startGate();
                        audio.play(Cue::Click);
                    } else {
                        // Check NPCs
                        int nearNpc = -1;
                        float bestD = 9999.0f;
                        for (int i = 0; i < int(world.npcs.size()); ++i) {
                            if (world.npcs[i].roleId == NpcRoleId::Hilda && !world.bakeryOpen) continue;
                            float d = dist(hero.pos, world.npcs[i].pos);
                            if (d <= world.npcs[i].interactRadius && d < bestD) { bestD = d; nearNpc = i; }
                        }
                        if (nearNpc >= 0) {
                            dialogue.startNpc(nearNpc);
                            audio.play(Cue::Talk);
                        } else {
                            // Check interactive outdoor landmarks (Herbs, JamDebris, CourierPack, Sluice, WatchFire, SurveyStone)
                            for (auto& o : world.objects) {
                                if (!o.active && o.kind != ObjKind::SurveyStone) continue;
                                if (!nearPt(hero.pos, o.pos, 36.0f)) continue;
                                if (o.kind == ObjKind::HerbNode) {
                                    o.active = false;
                                    camp.herbsMask |= (1 << o.tag);
                                    ++stats.herbs;
                                    hero.startInteract({o.pos.x - hero.pos.x, o.pos.y - hero.pos.y});
                                    hud.notify(TextFormat("Gathered Silverleaf Herb (%d herbs).", stats.herbs));
                                    audio.play(Cue::Loot);
                                    break;
                                } else if (o.kind == ObjKind::JamDebris) {
                                    camp.jamCleared = true;
                                    camp.millRestored = true;
                                    stats.coins += 15; stats.gainXp(14);
                                    hero.startInteract({o.pos.x - hero.pos.x, o.pos.y - hero.pos.y});
                                    world.syncWorldFlags(camp.millRestored, camp.sluiceOpened, camp.watchFireLit, camp.surveyRead, camp.courierFound);
                                    hud.notify("Cleared the weir! Wend Mill turns & Bakery Hilda reopens!", 3.8f);
                                    audio.play(Cue::QuestDone);
                                    break;
                                } else if (o.kind == ObjKind::CourierPack) {
                                    camp.courierFound = true;
                                    ++build.looseGems[5]; // Multi-Projectile Support Gem!
                                    stats.coins += 10;
                                    hero.startInteract({o.pos.x - hero.pos.x, o.pos.y - hero.pos.y});
                                    world.syncWorldFlags(camp.millRestored, camp.sluiceOpened, camp.watchFireLit, camp.surveyRead, camp.courierFound);
                                    hud.notify("Found Royal Sluice Key + Multi-Projectile Support Gem!", 3.8f);
                                    audio.play(Cue::QuestDone);
                                    break;
                                } else if (o.kind == ObjKind::SluiceGate) {
                                    if (camp.courierFound) {
                                        camp.sluiceOpened = true;
                                        camp.millRestored = true;
                                        stats.gainXp(16);
                                        hero.startInteract({0, -1});
                                        world.syncWorldFlags(camp.millRestored, camp.sluiceOpened, camp.watchFireLit, camp.surveyRead, camp.courierFound);
                                        hud.notify("Upstream Sluice opened! Wend Mill turns & Bakery reopens!", 3.8f);
                                        audio.play(Cue::QuestDone);
                                    } else {
                                        hud.notify("Sluice gate locked. Check the Missing Courier on Greyneedle Ridge.");
                                        audio.play(Cue::Blocked);
                                    }
                                    break;
                                } else if (o.kind == ObjKind::WatchFire) {
                                    camp.watchFireLit = true;
                                    stats.hp = std::min(stats.maxHp, stats.hp + 12);
                                    ++build.orbs[2];
                                    hero.startInteract({0, -1});
                                    world.syncWorldFlags(camp.millRestored, camp.sluiceOpened, camp.watchFireLit, camp.surveyRead, camp.courierFound);
                                    hud.notify("Relit the Ridge Watch Fire (+12 HP, +1 Orb of Alchemy)!");
                                    audio.play(Cue::QuestDone);
                                    break;
                                } else if (o.kind == ObjKind::SurveyStone) {
                                    camp.surveyRead = true;
                                    hud.notify("Survey Stone: 'Royal shaft beneath Hollow Depths (Floor 2)'.", 3.6f);
                                    audio.play(Cue::Talk);
                                    break;
                                }
                            }
                        }
                    }
                }
            }

            // Dodge roll (Shift)
            if (in.dodge && !hero.actionLocked()) {
                Vector2 dDir = Vector2LengthSqr(in.move) > 0.01f ? in.move : hero.aimDir;
                if (hero.startDodge(dDir)) {
                    route.clear();
                    audio.play(Cue::Dodge);
                }
            }

            // Right-click ground -> A* navigation (Explore & Dungeon share pathfinder)
            bool triggerRClick = in.rclick || (script.active && script.pendingWorldRClick);
            if (triggerRClick && hero.anim != HeroAnim::Fall) {
                combat.targetEnemyIdx = -1;
                Vector2 targetWorld = script.pendingWorldRClick
                    ? script.pendingWorldTarget
                    : cam.virtToWorld(in.mouseVirt);
                Vector2 actualGoal{};
                std::vector<Vector2> pts;
                bool routed = inDungeon
                    ? nav::computePath(dungeon, hero.pos, targetWorld, pts, actualGoal)
                    : nav::computePath(world, hero.pos, targetWorld, pts, actualGoal);
                if (routed) {
                    route.waypoints = std::move(pts);
                    route.active = true;
                    route.markerPos = actualGoal;
                    route.markerTimer = 0.55f;
                    route.markerBlocked = false;
                } else {
                    route.clear();
                    route.markerPos = targetWorld;
                    route.markerTimer = 0.65f;
                    route.markerBlocked = true;
                    audio.play(Cue::Blocked);
                }
            }

            // Hold-to-Attack (LMB or Space): if hovering/targeting enemy, close to skill range & strike!
            bool wantAttack = in.attack || (in.ldown && !(dialogue.open && in.mouseVirt.y >= H - 96));
            Vector2 moveDir = in.move;

            if (Vector2LengthSqr(moveDir) > 0.01f) {
                route.clear();
                combat.targetEnemyIdx = -1;
            } else if (in.ldown && in.mouseValid && !(dialogue.open && in.mouseVirt.y >= H - 96)) {
                Vector2 mWorld = cam.virtToWorld(in.mouseVirt);
                int hovered = combat.findEnemyAt(mWorld, 24.0f);
                if (hovered >= 0) combat.targetEnemyIdx = hovered;
            } else if (!in.ldown) {
                combat.targetEnemyIdx = -1;
            }

            if (hero.anim == HeroAnim::Dodge) {
                Vector2 dodgeDelta = Vector2Scale(hero.dodgeDir, 168.0f * FIXED_DT);
                hero.pos = inDungeon
                    ? dungeon.moveWithSlide(hero.pos, dodgeDelta, Hero::FOOT_RADIUS)
                    : world.moveWithSlide(hero.pos, dodgeDelta, Hero::FOOT_RADIUS);
                hero.tickAnimation(FIXED_DT, dodgeDelta, hero.dodgeDir, cast.speedMul);
            } else if (!hero.actionLocked()) {
                if (wantAttack) {
                    Vector2 aimWorld = Vector2Add(hero.pos, hero.aimDir);
                    if (in.ldown && in.mouseValid) {
                        aimWorld = cam.virtToWorld(in.mouseVirt);
                    } else if (in.attack && !combat.enemies.empty()) {
                        // Keyboard Space auto-faces nearest foe within generous skill range
                        int bestIdx = -1;
                        float bestD = (cast.range + 50.0f) * (cast.range + 50.0f);
                        for (int ei = 0; ei < int(combat.enemies.size()); ++ei) {
                            float d2 = distSq(hero.pos, combat.enemies[ei].pos);
                            if (d2 < bestD) { bestD = d2; bestIdx = ei; }
                        }
                        if (bestIdx >= 0) aimWorld = combat.enemies[bestIdx].pos;
                    }
                    if (combat.targetEnemyIdx >= 0 && combat.targetEnemyIdx < int(combat.enemies.size())) {
                        Vector2 ep = combat.enemies[combat.targetEnemyIdx].pos;
                        float d = dist(hero.pos, ep);
                        bool hasLos = inDungeon ? dungeon.lineClear(hero.pos, ep) : nav::lineOfSight(world, hero.pos, ep);
                        if (d > cast.range || !hasLos) {
                            std::vector<Vector2> pts;
                            Vector2 ag{};
                            bool ok = inDungeon ? nav::computePath(dungeon, hero.pos, ep, pts, ag)
                                                : nav::computePath(world, hero.pos, ep, pts, ag);
                            if (ok && !pts.empty()) {
                                moveDir = vecNorm({pts[0].x - hero.pos.x, pts[0].y - hero.pos.y});
                            } else {
                                moveDir = vecNorm({ep.x - hero.pos.x, ep.y - hero.pos.y});
                            }
                        } else if (combat.attackCooldown <= 0.0f) {
                            combat.triggerPlayerAttack(hero, cast, ep, stats, build, audio, cam, camp.surveyActive);
                        }
                    } else if (combat.attackCooldown <= 0.0f) {
                        combat.triggerPlayerAttack(hero, cast, aimWorld, stats, build, audio, cam, camp.surveyActive);
                    }
                } else if (route.active && !route.waypoints.empty()) {
                    Vector2 wp = route.waypoints.front();
                    Vector2 toWp{wp.x - hero.pos.x, wp.y - hero.pos.y};
                    float d = std::sqrt(toWp.x * toWp.x + toWp.y * toWp.y);
                    float maxStep = stats.spd * FIXED_DT;
                    if (d <= std::max(1.5f, maxStep)) {
                        hero.pos = inDungeon
                            ? dungeon.moveWithSlide(hero.pos, toWp, Hero::FOOT_RADIUS)
                            : world.moveWithSlide(hero.pos, toWp, Hero::FOOT_RADIUS);
                        route.waypoints.erase(route.waypoints.begin());
                        if (route.waypoints.empty()) route.active = false;
                    } else {
                        moveDir = {toWp.x / d, toWp.y / d};
                    }
                }

                Vector2 before = hero.pos;
                if (Vector2LengthSqr(moveDir) > 0.001f && !hero.actionLocked()) {
                    Vector2 desiredDelta = Vector2Scale(moveDir, stats.spd * FIXED_DT);
                    hero.pos = inDungeon
                        ? dungeon.moveWithSlide(hero.pos, desiredDelta, Hero::FOOT_RADIUS)
                        : world.moveWithSlide(hero.pos, desiredDelta, Hero::FOOT_RADIUS);
                }
                Vector2 actualDelta{hero.pos.x - before.x, hero.pos.y - before.y};
                hero.tickAnimation(FIXED_DT, actualDelta, moveDir, cast.speedMul);
                if (hero.stepPulse) audio.play(Cue::Step);
            } else {
                bool meleeNow = false, castNow = false;
                hero.tickAnimation(FIXED_DT, {0, 0}, {0, 0}, cast.speedMul, &meleeNow, &castNow);
                combat.executePlayerHitFrame(hero, cast, meleeNow, castNow, stats, build, audio, cam, camp.surveyActive);
            }

            // Update Combat simulation
            bool playerFell = false;
            if (inDungeon) {
                combat.update(FIXED_DT, hero, dungeon, stats, build, audio, cam, camp.surveyActive, playerFell);
                if (combat.dungeonBossKilled && !dungeon.cleared) {
                    dungeon.cleared = true;
                    camp.unlockedFloor = std::max(camp.unlockedFloor, std::min(3, dungeon.floor + 1));
                    if (dungeon.floor < 3) {
                        hud.notify(TextFormat("Floor %d Cleared! Portal opened at east end.", dungeon.floor), 3.6f);
                    } else {
                        hud.notify("The Royal Warden falls! Pull the Keystone at the Engine (E)!", 4.2f);
                    }
                    audio.play(Cue::QuestDone);
                }
            } else {
                combat.update(FIXED_DT, hero, world, stats, build, audio, cam, camp.surveyActive, playerFell);
                for (const auto& e : combat.enemies) {
                    if (e.isRidgeBoss) { camp.ridgeBossDefeated = false; goto ridgeAlive; }
                }
                if (!camp.ridgeBossDefeated) {
                    camp.ridgeBossDefeated = true;
                    hud.notify("Briarhollow Colossus felled! Greyneedle Ridge is safe.", 3.5f);
                }
                ridgeAlive:;
            }

            if (playerFell) {
                stats.hp = stats.maxHp;
                stats.flasks = stats.maxFlasks;
                returnToFrontier({664.0f, 780.0f}, "The watch carries you back to The Tallow Bed.");
                continue;
            }

            std::string lootMsg = combat.collectDrops(hero.pos, stats, build, audio);
            if (!lootMsg.empty()) hud.notify(lootMsg);
            build.sync(stats, camp.trainRanks);

            cam.update(hero.pos, moveDir, FIXED_DT);
            heroOccluded = inDungeon ? false : updateOcclusion(world.objects, hero.spriteRect(), hero.pos.y, FIXED_DT);
            hud.updateRegion(inDungeon ? dungeon.name() : world.regionName(hero.pos), FIXED_DT);
        }

        // Render to 480x270 virtual canvas
        BeginTextureMode(canvas);
        if (state == GameState::Intro) {
            drawIntroCard(introCard, introClock, heroAtlas);
        } else if (state == GameState::Ending) {
            drawEndingScreen(worldClock);
        } else {
            BeginMode2D(cam.raylibCam());
            bool inDungeon = (state == GameState::Dungeon);
            Vector2 mVirtNow{};
            screenToVirt(GetMousePosition(), dst, scale, mVirtNow);
            Vector2 mouseWorld = cam.virtToWorld(mVirtNow);

            if (inDungeon) {
                dungeon.drawFloor(worldClock);
            } else {
                ClearBackground(pal::grassA);
                world.drawGround(cam.viewRect(), worldClock);
            }

            if (route.markerTimer > 0.0f) {
                int mx = int(std::round(route.markerPos.x)), my = int(std::round(route.markerPos.y));
                if (route.markerBlocked) {
                    DrawLine(mx - 3, my - 3, mx + 3, my + 3, pal::crimson);
                    DrawLine(mx - 3, my + 3, mx + 3, my - 3, pal::crimson);
                } else {
                    float r = 2.0f + (1.0f - route.markerTimer / 0.55f) * 6.0f;
                    DrawCircleLines(mx, my, r, Fade(pal::gold, route.markerTimer / 0.55f));
                }
            }

            combat.drawDropsAndTelegraphs(worldClock, mouseWorld);

            // Y-sorted draw queue
            struct DrawItem { float y; int kind; int idx; };
            std::vector<DrawItem> list;
            if (!inDungeon) {
                for (int i = 0; i < int(world.objects.size()); ++i) {
                    const auto& o = world.objects[i];
                    list.push_back({o.baseY, 0, i});
                    if (o.upper.width > 0.0f) list.push_back({o.baseY + 0.05f, 1, i});
                }
                for (int i = 0; i < int(world.npcs.size()); ++i) {
                    if (world.npcs[i].roleId == NpcRoleId::Hilda && !world.bakeryOpen) continue;
                    list.push_back({world.npcs[i].pos.y, 2, i});
                }
            }
            for (int i = 0; i < int(combat.enemies.size()); ++i) {
                list.push_back({combat.enemies[i].pos.y, 4, i});
            }
            list.push_back({hero.pos.y, 3, 0});

            std::stable_sort(list.begin(), list.end(), [](const DrawItem& a, const DrawItem& b) { return a.y < b.y; });

            for (const auto& item : list) {
                if (item.kind == 0) {
                    const auto& o = world.objects[item.idx];
                    if (o.kind == ObjKind::Inn) world_art::drawInnBase(o.pos, worldClock);
                    else if (o.kind == ObjKind::LushTree) DrawTexture(world.bank.treeLushBase, int(o.pos.x) - 27, int(o.pos.y) - 63, WHITE);
                    else if (o.kind == ObjKind::PineTree) DrawTexture(world.bank.treePineBase, int(o.pos.x) - 23, int(o.pos.y) - 63, WHITE);
                    else if (o.kind == ObjKind::Watchtower) DrawTexture(world.bank.watchtowerBase, int(o.pos.x) - 32, int(o.pos.y) - 73, WHITE);
                    else if (o.kind == ObjKind::Bakery || o.kind == ObjKind::Smithy || o.kind == ObjKind::Alchemist ||
                             o.kind == ObjKind::TownHall || o.kind == ObjKind::GuildHall || o.kind == ObjKind::Cottage ||
                             o.kind == ObjKind::MillHouse) {
                        world_art::drawBuildingBase(o.kind, o.pos, worldClock, camp.millRestored, world.bakeryOpen);
                        if (o.kind == ObjKind::MillHouse) {
                            float ang = camp.millRestored ? worldClock * 55.0f : 0.0f;
                            DrawTexturePro(world.bank.millWheel, {0, 0, 28, 28},
                                           {o.pos.x - 42.0f, o.pos.y - 10.0f, 28, 28}, {14, 14}, ang, WHITE);
                        }
                    } else {
                        world_art::drawProp(o, world.bank, worldClock, camp.millRestored);
                    }
                } else if (item.kind == 1) {
                    const auto& o = world.objects[item.idx];
                    Color cTint{255, 255, 255, uint8_t(255.0f * o.fadeAlpha)};
                    if (o.kind == ObjKind::Inn) world_art::drawInnUpper(o.pos, worldClock, o.fadeAlpha);
                    else if (o.kind == ObjKind::LushTree) DrawTexture(world.bank.treeLushCanopy, int(o.pos.x) - 27, int(o.pos.y) - 63, cTint);
                    else if (o.kind == ObjKind::PineTree) DrawTexture(world.bank.treePineCanopy, int(o.pos.x) - 23, int(o.pos.y) - 63, cTint);
                    else if (o.kind == ObjKind::Watchtower) DrawTexture(world.bank.watchtowerUpper, int(o.pos.x) - 32, int(o.pos.y) - 73, cTint);
                    else if (o.kind == ObjKind::Bakery || o.kind == ObjKind::Smithy || o.kind == ObjKind::Alchemist ||
                             o.kind == ObjKind::TownHall || o.kind == ObjKind::GuildHall || o.kind == ObjKind::Cottage ||
                             o.kind == ObjKind::MillHouse) {
                        world_art::drawBuildingUpper(o.kind, o.pos, worldClock, o.fadeAlpha, world.bakeryOpen);
                    }
                } else if (item.kind == 2) {
                    world.npcs[item.idx].draw(worldClock);
                } else if (item.kind == 4) {
                    const auto& e = combat.enemies[item.idx];
                    Color tint = e.chillTimer > 0.0f ? Color{150, 210, 255, 255} : WHITE;
                    monsterAtlas.draw(e.kind, e.pos, e.facing.x < 0.0f, e.hurtFlash, 1.0f, tint);
                } else {
                    hero.draw(heroAtlas);
                }
            }

            if (heroOccluded) hero.drawSilhouette(heroAtlas);
            combat.drawEnemyHealthBars();
            combat.drawProjectilesAndFx(monsterAtlas, worldClock);

            // Context prompts
            if (!dialogue.open) {
                if (inDungeon) {
                    if (nearPt(hero.pos, dungeon.spawnPos, 28.0f)) DrawText("E: Return to Gate", int(dungeon.spawnPos.x) - 32, int(dungeon.spawnPos.y) - 28, 9, pal::jade);
                    if (dungeon.floor == 2 && !dungeon.secretChestLooted && nearPt(hero.pos, dungeon.secretChest, 28.0f)) DrawText("E: Open Cache", int(dungeon.secretChest.x) - 26, int(dungeon.secretChest.y) - 20, 9, pal::gold);
                    if (dungeon.cleared && dungeon.floor < 3 && nearPt(hero.pos, dungeon.exitPortal, 28.0f)) DrawText("E: Descend", int(dungeon.exitPortal.x) - 22, int(dungeon.exitPortal.y) - 28, 9, pal::violet);
                    if (dungeon.floor == 3 && dungeon.cleared && nearPt(hero.pos, dungeon.bossEngine, 48.0f)) DrawText("E: Pull Keystone", int(dungeon.bossEngine.x) - 32, int(dungeon.bossEngine.y) - 42, 9, pal::amber);
                } else {
                    bool prompted = false;
                    for (const auto& npc : world.npcs) {
                        if (npc.roleId == NpcRoleId::Hilda && !world.bakeryOpen) continue;
                        if (nearPt(hero.pos, npc.pos, npc.interactRadius)) {
                            npc.drawPrompt(worldClock);
                            prompted = true;
                            break;
                        }
                    }
                    if (!prompted && nearPt(hero.pos, {2400.0f, 898.0f}, 44.0f)) {
                        DrawText("E: Enter The Hollow Gate", 2345, 830, 10, pal::violet);
                    } else if (!prompted) {
                        for (const auto& o : world.objects) {
                            if ((!o.active && o.kind != ObjKind::SurveyStone) || !nearPt(hero.pos, o.pos, 30.0f)) continue;
                            if (o.kind == ObjKind::HerbNode || o.kind == ObjKind::JamDebris ||
                                o.kind == ObjKind::CourierPack || o.kind == ObjKind::SluiceGate ||
                                o.kind == ObjKind::WatchFire || o.kind == ObjKind::SurveyStone) {
                                DrawText(TextFormat("E: %s", o.label.c_str()), int(o.pos.x) - 28, int(o.pos.y) - 34, 9, pal::amber);
                                break;
                            }
                        }
                    }
                }
            }

            if (debugOverlay && !inDungeon) {
                Rectangle v = cam.viewRect();
                int cx0 = std::max(0, int(v.x / NAV_CELL)), cy0 = std::max(0, int(v.y / NAV_CELL));
                int cx1 = std::min(NAV_W - 1, int((v.x + v.width) / NAV_CELL) + 1);
                int cy1 = std::min(NAV_H - 1, int((v.y + v.height) / NAV_CELL) + 1);
                for (int cy = cy0; cy <= cy1; ++cy)
                    for (int cx = cx0; cx <= cx1; ++cx)
                        if (world.isSolidCell(cx, cy)) DrawRectangle(cx * NAV_CELL, cy * NAV_CELL, NAV_CELL, NAV_CELL, {220, 60, 60, 75});
                DrawCircleLines(int(hero.pos.x), int(hero.pos.y), Hero::FOOT_RADIUS, pal::jade);
            }

            EndMode2D();

            CastProfile cast = build.resolve(stats.atk);
            Vector2 mVirt{};
            screenToVirt(GetMousePosition(), dst, scale, mVirt);
            hud.draw(stats, build, cast, camp, combat, hero.pos, inDungeon, combat.attackCooldown, hero.dodgeCooldown, audio.muted, debugOverlay);
            dialogue.draw(world.npcs, stats, camp, mVirt);
            if (invUI.open) invUI.draw(build, stats, camp, mVirt);
            if (journalOpen) drawJournalOverlay(camp, stats);
            if (mapUI.open) mapUI.draw(hero.pos, camp);
        }
        EndTextureMode();

        if (!shotToSave.empty()) saveCanvasPng(canvas, shotToSave, 3);

        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexturePro(canvas.texture, {0.0f, 0.0f, float(W), -float(H)}, dst, {0.0f, 0.0f}, 0.0f, WHITE);
        EndDrawing();
    }

    if (script.active && !script.finished) script.writeLogAndFinish();

    audio.shutdown();
    world.unload();
    monsterAtlas.unload();
    heroAtlas.unload();
    UnloadRenderTexture(canvas);
    CloseWindow();
    return script.active ? script.exitCode : 0;
}
