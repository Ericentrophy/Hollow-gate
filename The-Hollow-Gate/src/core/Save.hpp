#pragma once
// Binary save/load for The Hollow Gate (v10) with CRC32 integrity verification,
// plus full migration from legacy v1-v3 saves (magic 0x47575448).

#include "game/Build.hpp"
#include "game/Campaign.hpp"
#include <bit>
#include <filesystem>
#include <fstream>
#include <stdexcept>

namespace hg {

struct SaveSystem {
    static constexpr uint32_t MAGIC = 0x47575448u; // "HTWG"
    static constexpr uint32_t VERSION = 10u;

    std::vector<unsigned char> bytes;
    size_t cursor = 0;
    bool reading = false;

    static void check(bool ok) {
        if (!ok) throw std::runtime_error("Invalid or corrupt save.");
    }

    void word(uint32_t& v) {
        if (reading) {
            check(cursor + 4 <= bytes.size());
            v = 0;
            for (int s = 0; s < 32; s += 8) v |= uint32_t(bytes[cursor++]) << s;
        } else {
            for (int s = 0; s < 32; s += 8) bytes.push_back(static_cast<unsigned char>(v >> s));
        }
    }

    void integer(int& x, int lo = 0, int hi = 10000000) {
        uint32_t u = std::bit_cast<uint32_t>(x);
        word(u);
        x = std::bit_cast<int>(u);
        check(x >= lo && x <= hi);
    }

    void flag(bool& b) {
        int v = b ? 1 : 0;
        integer(v, 0, 1);
        b = (v != 0);
    }

    static uint32_t crc32(const std::vector<unsigned char>& b) {
        uint32_t c = ~0u;
        for (auto v : b) {
            c ^= v;
            for (int k = 0; k < 8; ++k) c = (c >> 1) ^ ((c & 1u) ? 0xedb88320u : 0u);
        }
        return ~c;
    }

    void serializeV10(PlayerStats& p, CampaignState& c, BuildSystem& b, Vector2& heroPos) {
        for (int* n : {&p.hp, &p.level, &p.exp, &p.flasks, &p.maxFlasks, &p.coins, &p.materials, &p.herbs, &p.seals}) {
            integer(*n);
        }
        check(p.level >= 1 && p.level <= 1000);

        int hx = int(std::round(heroPos.x));
        int hy = int(std::round(heroPos.y));
        integer(hx, 0, MAP_W);
        integer(hy, 0, MAP_H);
        if (reading) heroPos = {float(hx), float(hy)};

        integer(c.herbsMask, 0, 7);
        flag(c.jamCleared);
        flag(c.courierFound);
        flag(c.sluiceOpened);
        flag(c.watchFireLit);
        flag(c.surveyRead);
        flag(c.millRestored);
        flag(c.ridgeBossDefeated);

        for (auto& r : c.trainRanks) integer(r, 0, 100);
        for (auto& a : c.affinity) integer(a, 0, 100);
        for (auto& q : c.questStep) integer(q, 0, 2);
        integer(c.townProsperity, 0, 4);
        flag(c.bakeryFreeMealUsed);

        integer(c.unlockedFloor, 1, 3);
        integer(c.selectedFloor, 1, 3);
        check(c.selectedFloor <= c.unlockedFloor);
        flag(c.floor2ShortcutOpened);
        flag(c.wardenDefeated);
        flag(c.surveyActive);
        integer(c.surveyMod, 0, 2);

        for (auto& o : b.orbs) integer(o);
        for (auto& g : b.looseGems) integer(g);
        integer(b.passiveMask, 1, 127);
        integer(b.chosenSkill, 0, 2);
        check((b.passiveMask & 1) != 0);

        int count = int(b.items.size());
        integer(count, 1, 64);
        if (reading) b.items.resize(size_t(count));
        for (auto& g : b.items) {
            integer(g.kind, 0, 3);
            integer(g.rarity, 0, 3);
            integer(g.x, 0, 9);
            integer(g.y, 0, 5);
            integer(g.implicit, 1, 4);
            flag(g.equipped);
            int n = int(g.affixes.size());
            integer(n, 0, 6);
            if (reading) g.affixes.resize(size_t(n));
            for (auto& a : g.affixes) {
                integer(a.stat, 0, 3);
                integer(a.mode, 0, 2);
                integer(a.value, 1, 40);
            }
            for (int i = 0; i < 7; ++i) {
                integer(g.colors[i], 0, 2);
                integer(g.gems[i], -1, 6);
                if (g.gems[i] >= 0) check(GEM_COLORS[g.gems[i]] == g.colors[i]);
            }
            integer(g.links, 0, 63);
        }
        check(b.points(p.level) >= 0);
        b.sync(p, c.trainRanks);
    }

    // Migrates legacy v1-v3 saves (from original CampaignSave.hpp) into the remake!
    void migrateLegacyV1toV3(uint32_t ver, PlayerStats& p, CampaignState& c, BuildSystem& b) {
        int potions = 1;
        for (int* n : {&p.hp, &p.level, &p.exp, &potions, &p.coins, &p.materials, &p.herbs, &p.seals}) {
            integer(*n);
        }
        p.flasks = std::clamp(potions, 1, 5);
        p.maxFlasks = std::max(3, p.flasks);

        bool vRoom = false, sealed = false;
        int entry = 1, unlocked = 1;
        flag(vRoom);
        flag(sealed);
        integer(entry, 1, 3);
        integer(unlocked, 1, 3);
        c.unlockedFloor = unlocked;
        c.selectedFloor = std::min(entry, unlocked);
        c.wardenDefeated = sealed;

        for (int i = 0; i < 4; ++i) integer(c.trainRanks[i], 0, 1000);
        for (int i = 0; i < 11; ++i) {
            bool rest = false;
            int paid = 0, deliv = 0;
            flag(rest);
            integer(paid, 0, 100);
            integer(deliv, 0, 100);
            if (i == 6 && rest) {
                // Mill restored in legacy save -> preserve restored state!
                c.millRestored = true;
                c.jamCleared = true;
            }
            if (rest && i >= 2) c.townProsperity = std::min(4, c.townProsperity + 1);
        }
        for (int i = 0; i < 10; ++i) {
            int aff = 0, st = 0;
            integer(aff, 0, 100);
            integer(st, 0, 2);
            if (i < 8) {
                c.affinity[i] = aff;
                c.questStep[i] = st;
            }
        }
        for (auto& o : b.orbs) integer(o);
        for (auto& lg : b.looseGems) integer(lg);
        integer(b.passiveMask, 1, 127);
        integer(b.chosenSkill, 0, 2);

        int count = 0;
        integer(count, 1, 64);
        b.items.resize(size_t(count));
        for (auto& g : b.items) {
            integer(g.kind, 0, 3);
            integer(g.rarity, 0, 3);
            integer(g.x, 0, 9);
            integer(g.y, 0, 5);
            integer(g.implicit, 1, 4);
            flag(g.equipped);
            int n = 0;
            integer(n, 0, 6);
            g.affixes.resize(size_t(n));
            for (auto& a : g.affixes) {
                integer(a.stat, 0, 3);
                integer(a.mode, 0, 2);
                integer(a.value, 1, 30);
            }
            for (int i = 0; i < 7; ++i) {
                integer(g.colors[i], 0, 2);
                integer(g.gems[i], -1, 6);
            }
            integer(g.links, 0, 63);
            if (ver < 3 && g.kind >= 2) {
                for (auto& gem : g.gems) {
                    if (gem >= 0) { ++b.looseGems[gem]; gem = -1; }
                }
            }
        }
        if (ver >= 2) {
            int lantern = 0;
            integer(lantern, 0, 3);
            if (lantern == 3) p.maxFlasks = std::max(p.maxFlasks, 3);
        }
        if (ver >= 3) {
            int mapRoll = 0;
            integer(mapRoll, 0, 2);
            if (mapRoll > 0) { c.surveyActive = true; c.surveyMod = mapRoll; }
        }
        b.sync(p, c.trainRanks);
    }

    static bool write(const std::filesystem::path& path, PlayerStats p, CampaignState c, BuildSystem b, Vector2 heroPos) {
        try {
            SaveSystem body;
            body.serializeV10(p, c, b, heroPos);
            SaveSystem file;
            uint32_t m = MAGIC, ver = VERSION, n = uint32_t(body.bytes.size()), h = crc32(body.bytes);
            file.word(m); file.word(ver); file.word(n); file.word(h);
            file.bytes.insert(file.bytes.end(), body.bytes.begin(), body.bytes.end());
            auto stage = path;
            stage += ".tmp";
            std::ofstream out(stage, std::ios::binary | std::ios::trunc);
            out.write(reinterpret_cast<const char*>(file.bytes.data()), std::streamsize(file.bytes.size()));
            out.close();
            check(bool(out));
            std::filesystem::rename(stage, path);
            return true;
        } catch (...) {
            return false;
        }
    }

    static bool load(const std::filesystem::path& path, PlayerStats& player, CampaignState& camp,
                     BuildSystem& build, Vector2& heroPos, bool& outMigrated) {
        outMigrated = false;
        try {
            std::ifstream in(path, std::ios::binary | std::ios::ate);
            auto size = in.tellg();
            check(size >= 16 && size <= 1048576);
            in.seekg(0);

            SaveSystem file;
            file.reading = true;
            file.bytes.resize(size_t(size));
            in.read(reinterpret_cast<char*>(file.bytes.data()), size);
            check(bool(in));

            uint32_t m = 0, ver = 0, n = 0, h = 0;
            file.word(m); file.word(ver); file.word(n); file.word(h);
            check(m == MAGIC && ((ver >= 1 && ver <= 3) || ver == VERSION));
            check(n == file.bytes.size() - 16);

            SaveSystem body;
            body.reading = true;
            body.bytes.assign(file.bytes.begin() + 16, file.bytes.end());
            check(crc32(body.bytes) == h);

            PlayerStats p;
            CampaignState c;
            BuildSystem b;
            Vector2 pos{664.0f, 780.0f};

            if (ver == VERSION) {
                body.serializeV10(p, c, b, pos);
                check(body.cursor == body.bytes.size());
            } else {
                body.migrateLegacyV1toV3(ver, p, c, b);
                outMigrated = true;
            }

            player = p;
            camp = std::move(c);
            build = std::move(b);
            heroPos = pos;
            return true;
        } catch (...) {
            return false;
        }
    }
};

} // namespace hg
