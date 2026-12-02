#pragma once
// World map state: pre-rendered organic ground, 8px collision grid, pre-baked sprite bank,
// dynamic mill/bakery/sluice/watchfire state, and axis-separated movement with corner nudge.

#include "art/WorldArt.hpp"
#include "entity/Npc.hpp"
#include "world/MapData.hpp"

namespace hg {

struct WorldMap {
    RenderTexture2D groundRT{};
    Texture2D groundFallback{};
    bool usingRT = false;
    bool groundLoaded = false;
    world_art::WorldSpriteBank bank;

    std::array<uint8_t, NAV_W * NAV_H> solid{};
    std::vector<WorldObject> objects;
    std::vector<Npc> npcs;

    bool millRestored = false;
    bool bakeryOpen = false;
    bool sluiceOpened = false;
    bool watchFireLit = false;
    bool surveyRead = false;
    bool courierFound = false;

    static bool tileIsSolid(char ch, int tx, int ty) {
        (void)tx;
        if (ch == '#' || ch == 'T' || ch == 'f') return true;
        if (ch == '~') {
            if (ty == 58 || ty == 59 || ty == 79 || ty == 80) return false;
            return true;
        }
        return false;
    }

    int gridW() const { return NAV_W; }
    int gridH() const { return NAV_H; }
    bool inBoundsCell(int cx, int cy) const { return cx >= 0 && cy >= 0 && cx < NAV_W && cy < NAV_H; }
    bool isSolidCell(int cx, int cy) const { return !inBoundsCell(cx, cy) || solid[cy * NAV_W + cx] != 0; }

    void markRectSolid(Rectangle r, bool val = true) {
        int x0 = std::max(0, int(std::floor(r.x / NAV_CELL)));
        int y0 = std::max(0, int(std::floor(r.y / NAV_CELL)));
        int x1 = std::min(NAV_W - 1, int(std::floor((r.x + r.width - 0.01f) / NAV_CELL)));
        int y1 = std::min(NAV_H - 1, int(std::floor((r.y + r.height - 0.01f) / NAV_CELL)));
        for (int cy = y0; cy <= y1; ++cy)
            for (int cx = x0; cx <= x1; ++cx)
                solid[cy * NAV_W + cx] = val ? 1 : 0;
    }

    void rebuildCollision() {
        solid.fill(0);
        for (int ty = 0; ty < MAP_TILES_H; ++ty)
            for (int tx = 0; tx < MAP_TILES_W; ++tx)
                if (tileIsSolid(FRONTIER_TILES[ty][tx], tx, ty))
                    markRectSolid({float(tx * TILE), float(ty * TILE), float(TILE), float(TILE)});

        for (const auto& obj : objects) {
            if (obj.kind == ObjKind::FlourCart && !millRestored) continue;
            if (obj.kind == ObjKind::JamDebris && !obj.active) continue;
            if (obj.foot.width > 0.0f) markRectSolid(obj.foot);
        }
        for (const auto& n : npcs) {
            if (n.roleId == NpcRoleId::Hilda && !bakeryOpen) continue;
            markRectSolid({n.pos.x - 4.0f, n.pos.y - 4.0f, 8.0f, 5.0f});
        }
    }

    void init() {
        bank.build();
        objects.clear();
        npcs.clear();

        auto addNpc = [&](NpcRoleId rid, Vector2 p, const char* nm, const char* rl, std::vector<std::string> lines) {
            Npc n;
            n.roleId = rid;
            n.name = nm;
            n.role = rl;
            n.pos = p;
            n.lines = std::move(lines);
            npcs.push_back(std::move(n));
        };

        for (const auto& spec : frontierObjects()) {
            switch (spec.kind) {
                case ObjKind::NpcOdile:
                    addNpc(NpcRoleId::Odile, {spec.x, spec.y}, "Odile Marrow", "Innkeeper, The Tallow Bed", {
                        "You'll be the one with the crested scroll. Room's paid by the mayor--don't ask me why.",
                        "Mill's gone quiet since the weir jammed. No flour by week's end, no bread for anybody.",
                        "River path runs south past the reeds. Greyneedle Ridge climbs north, if you'd rather the long way."
                    });
                    continue;
                case ObjKind::NpcHilda:
                    addNpc(NpcRoleId::Hilda, {spec.x, spec.y}, "Baker Hilda", "Wendmere Bakery", {
                        "Fresh flour at last! Tobias sent two carts up from the mill before noon.",
                        "Take a warm loaf whenever you pass--you've kept half the village fed."
                    });
                    continue;
                case ObjKind::NpcGarrick:
                    addNpc(NpcRoleId::Garrick, {spec.x, spec.y}, "Smith Garrick", "Garrick's Forge", {
                        "That royal seal on your writ--I've hammered the same mark on sluice iron up the ridge.",
                        "Bring me coins or iron scrap and I'll temper your edge or harden your mail."
                    });
                    continue;
                case ObjKind::NpcCora:
                    addNpc(NpcRoleId::Cora, {spec.x, spec.y}, "Merchant Cora", "Traveling Provisioner", {
                        "Court riders bought every survey chart in the valley, then vanished toward the gate.",
                        "I've orbs, spare steel, and room in my pack if you're hauling spoils out of the ruins."
                    });
                    continue;
                case ObjKind::NpcVespera:
                    addNpc(NpcRoleId::Vespera, {spec.x, spec.y}, "Vespera", "Frontier Alchemist", {
                        "Silverleaf only roots along clean river water. With the mill choked, the banks are souring.",
                        "Fetch river herbs and I can strengthen your flasks for the deep floors."
                    });
                    continue;
                case ObjKind::NpcThorne:
                    addNpc(NpcRoleId::Thorne, {spec.x, spec.y}, "Capt. Thorne", "Frontier Watch", {
                        "Shield Guards overcommit their overhead swings--step behind their shield arm.",
                        "Archers telegraph their sightline. Duck behind stone or close fast."
                    });
                    continue;
                case ObjKind::NpcAldous:
                    addNpc(NpcRoleId::Aldous, {spec.x, spec.y}, "Mayor Aldous", "Wendmere Town Hall", {
                        "Your banishment writ wasn't issued by mistake. Someone wanted eyes near the Hollow Gate.",
                        "Help the village survive the frontier and every craftsman here will back your descent."
                    });
                    continue;
                case ObjKind::NpcTobias:
                    addNpc(NpcRoleId::Tobias, {spec.x, spec.y}, "Miller Tobias", "Wend Mill", {
                        "Driftwood and rift-root wedged the wheel dead. Either clear the jam or pull the ridge sluice!",
                        "Notice that old survey stone by the bank? The crown carved maintenance shafts under this valley."
                    });
                    continue;
                default: break;
            }

            WorldObject obj;
            obj.kind = spec.kind;
            obj.pos = {spec.x, spec.y};
            obj.baseY = spec.y;
            obj.tag = spec.tag;
            obj.label = spec.label ? spec.label : "";

            switch (spec.kind) {
                case ObjKind::Inn:
                    obj.foot = {spec.x - 55.0f, spec.y - 32.0f, 110.0f, 32.0f};
                    obj.upper = {spec.x - 62.0f, spec.y - 102.0f, 124.0f, 70.0f};
                    break;
                case ObjKind::Bakery:
                case ObjKind::MillHouse:
                    obj.foot = {spec.x - 41.0f, spec.y - 28.0f, 82.0f, 28.0f};
                    obj.upper = {spec.x - 46.0f, spec.y - 66.0f, 92.0f, 40.0f};
                    break;
                case ObjKind::TownHall:
                case ObjKind::GuildHall:
                    obj.foot = {spec.x - 47.0f, spec.y - 28.0f, 94.0f, 28.0f};
                    obj.upper = {spec.x - 52.0f, spec.y - 60.0f, 104.0f, 34.0f};
                    break;
                case ObjKind::Smithy:
                case ObjKind::Alchemist:
                case ObjKind::Cottage:
                    obj.foot = {spec.x - 37.0f, spec.y - 28.0f, 74.0f, 28.0f};
                    obj.upper = {spec.x - 42.0f, spec.y - 60.0f, 84.0f, 34.0f};
                    break;
                case ObjKind::MerchantWagon:
                    obj.foot = {spec.x - 24.0f, spec.y - 14.0f, 48.0f, 14.0f};
                    obj.upper = {spec.x - 32.0f, spec.y - 45.0f, 64.0f, 32.0f};
                    break;
                case ObjKind::Watchtower:
                    obj.foot = {spec.x - 21.0f, spec.y - 22.0f, 42.0f, 22.0f};
                    obj.upper = {spec.x - 24.0f, spec.y - 68.0f, 48.0f, 46.0f};
                    break;
                case ObjKind::HollowGate:
                    obj.foot = {spec.x - 28.0f, spec.y - 16.0f, 56.0f, 16.0f};
                    obj.upper = {spec.x - 34.0f, spec.y - 68.0f, 68.0f, 52.0f};
                    break;
                case ObjKind::LushTree:
                case ObjKind::PineTree:
                    obj.foot = {spec.x - 4.0f, spec.y - 6.0f, 8.0f, 7.0f};
                    obj.upper = {spec.x - 18.0f, spec.y - 54.0f, 36.0f, 46.0f};
                    break;
                case ObjKind::Well:
                    obj.foot = {spec.x - 11.0f, spec.y - 10.0f, 22.0f, 11.0f};
                    obj.upper = {spec.x - 12.0f, spec.y - 30.0f, 24.0f, 20.0f};
                    break;
                case ObjKind::SluiceGate:
                    obj.foot = {spec.x - 15.0f, spec.y - 12.0f, 30.0f, 12.0f};
                    break;
                case ObjKind::SurveyStone:
                    obj.foot = {spec.x - 7.0f, spec.y - 6.0f, 14.0f, 6.0f};
                    break;
                case ObjKind::FlourCart:
                    obj.foot = {spec.x - 12.0f, spec.y - 7.0f, 24.0f, 7.0f};
                    break;
                case ObjKind::RockCluster:
                    obj.foot = {spec.x - 10.0f, spec.y - 8.0f, 20.0f, 8.0f};
                    break;
                case ObjKind::JamDebris:
                    obj.foot = {spec.x - 12.0f, spec.y - 6.0f, 24.0f, 6.0f};
                    break;
                case ObjKind::Waypost:
                    obj.foot = {spec.x - 3.0f, spec.y - 4.0f, 6.0f, 4.0f};
                    obj.upper = {spec.x - 12.0f, spec.y - 24.0f, 26.0f, 20.0f};
                    break;
                case ObjKind::LampPost:
                    obj.foot = {spec.x - 2.0f, spec.y - 3.0f, 4.0f, 3.0f};
                    obj.upper = {spec.x - 4.0f, spec.y - 31.0f, 8.0f, 27.0f};
                    break;
                case ObjKind::WoodBench:
                    obj.foot = {spec.x - 10.0f, spec.y - 6.0f, 20.0f, 6.0f};
                    break;
                case ObjKind::CrateStack:
                    obj.foot = {spec.x - 8.0f, spec.y - 8.0f, 17.0f, 8.0f};
                    break;
                default: break;
            }
            objects.push_back(std::move(obj));
        }

        rebuildCollision();

        Image groundImg = world_art::buildGroundImage(FRONTIER_TILES);
        Texture2D tempTex = LoadTextureFromImage(groundImg);
        UnloadImage(groundImg);

        groundRT = LoadRenderTexture(MAP_W, MAP_H);
        if (groundRT.id != 0) {
            SetTextureFilter(groundRT.texture, TEXTURE_FILTER_POINT);
            BeginTextureMode(groundRT);
            ClearBackground(pal::grassA);
            DrawTexture(tempTex, 0, 0, WHITE);
            EndTextureMode();
            UnloadTexture(tempTex);
            usingRT = true;
            groundLoaded = true;
        } else {
            SetTextureFilter(tempTex, TEXTURE_FILTER_POINT);
            groundFallback = tempTex;
            usingRT = false;
            groundLoaded = (groundFallback.id != 0);
        }
    }

    void syncWorldFlags(bool millDone, bool sluiceDone, bool fireDone, bool surveyDone, bool courierDone) {
        bool changed = (millRestored != millDone) || (sluiceOpened != sluiceDone);
        millRestored = millDone;
        bakeryOpen = millDone;
        sluiceOpened = sluiceDone;
        watchFireLit = fireDone;
        surveyRead = surveyDone;
        courierFound = courierDone;

        for (auto& o : objects) {
            if (o.kind == ObjKind::JamDebris) o.active = !millRestored;
            if (o.kind == ObjKind::SluiceGate) o.active = !sluiceOpened;
            if (o.kind == ObjKind::WatchFire) o.active = !watchFireLit;
            if (o.kind == ObjKind::CourierPack) o.active = !courierFound;
        }
        if (changed) rebuildCollision();
    }

    void unload() {
        bank.unload();
        if (usingRT && groundRT.id != 0) UnloadRenderTexture(groundRT);
        if (!usingRT && groundFallback.id != 0) UnloadTexture(groundFallback);
        groundLoaded = false;
    }

    bool circleBlocked(Vector2 p, float r) const {
        if (p.x - r < 0.0f || p.y - r < 0.0f || p.x + r >= MAP_W || p.y + r >= MAP_H) return true;
        int x0 = int(std::floor((p.x - r) / NAV_CELL));
        int y0 = int(std::floor((p.y - r) / NAV_CELL));
        int x1 = int(std::floor((p.x + r) / NAV_CELL));
        int y1 = int(std::floor((p.y + r) / NAV_CELL));
        for (int cy = y0; cy <= y1; ++cy) {
            for (int cx = x0; cx <= x1; ++cx) {
                if (!isSolidCell(cx, cy)) continue;
                Rectangle cell{float(cx * NAV_CELL), float(cy * NAV_CELL), float(NAV_CELL), float(NAV_CELL)};
                if (CheckCollisionCircleRec(p, r, cell)) return true;
            }
        }
        return false;
    }

    Vector2 moveWithSlide(Vector2 pos, Vector2 delta, float radius) const {
        Vector2 out = pos;
        if (std::abs(delta.x) > 1e-5f) {
            Vector2 cand{out.x + delta.x, out.y};
            if (!circleBlocked(cand, radius)) out.x = cand.x;
            else if (!circleBlocked({cand.x, out.y - 2.0f}, radius)) { out.x = cand.x; out.y -= 2.0f; }
            else if (!circleBlocked({cand.x, out.y + 2.0f}, radius)) { out.x = cand.x; out.y += 2.0f; }
        }
        if (std::abs(delta.y) > 1e-5f) {
            Vector2 cand{out.x, out.y + delta.y};
            if (!circleBlocked(cand, radius)) out.y = cand.y;
            else if (!circleBlocked({out.x - 2.0f, cand.y}, radius)) { out.x -= 2.0f; out.y = cand.y; }
            else if (!circleBlocked({out.x + 2.0f, cand.y}, radius)) { out.x += 2.0f; out.y = cand.y; }
        }
        return out;
    }

    const char* regionName(Vector2 p) const {
        if (nearPt(p, {664.0f, 780.0f}, 95.0f)) return "WENDMERE - The Tallow Bed";
        if (p.x < 1080.0f && p.y > 540.0f && p.y < 1200.0f) return "WENDMERE - Village Square";
        if (p.x >= 1080.0f && p.x < 1500.0f && p.y > 760.0f && p.y < 1050.0f) return "RIVER WEND - Bridge";
        if (p.y <= 580.0f && p.x >= 1280.0f) return "GREYNEEDLE RIDGE";
        if (p.y >= 1050.0f && p.x >= 1100.0f) return "WEND MILL - Riverbank";
        if (p.x >= 2150.0f) return "THE HOLLOW GATE";
        return "EASTERN ROAD";
    }

    void drawGround(Rectangle view, float time) const {
        if (usingRT) {
            Rectangle src{view.x, float(MAP_H) - (view.y + view.height), view.width, -view.height};
            DrawTextureRec(groundRT.texture, src, {view.x, view.y}, WHITE);
        } else if (groundLoaded) {
            DrawTextureRec(groundFallback, view, {view.x, view.y}, WHITE);
        }
        world_art::drawAnimatedWater(FRONTIER_TILES, view, time);
    }
};

} // namespace hg
