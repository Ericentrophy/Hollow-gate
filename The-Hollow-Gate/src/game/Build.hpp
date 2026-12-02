#pragma once
// Path-of-Exile-inspired itemization, socket/link resolution, crafting orbs,
// 10x6 grid pack, compact passive tree, and pre-equip/pre-craft comparison preview.

#include "art/Palette.hpp"
#include "core/Types.hpp"
#include <bit>
#include <random>
#include <span>

namespace hg {

enum class ModType { Flat = 0, Increased = 1, More = 2 };
struct StatMod { ModType type; double value; };

inline double evalFinalStat(double base, std::span<const StatMod> mods) {
    double flat = 0.0, inc = 0.0, more = 1.0;
    for (auto m : mods) {
        if (m.type == ModType::Flat) flat += m.value;
        else if (m.type == ModType::Increased) inc += m.value;
        else more *= std::max(0.0, 1.0 + m.value / 100.0);
    }
    return std::max(0.0, base + flat) * std::max(0.0, 1.0 + inc / 100.0) * more;
}

inline constexpr std::array<const char*, 4> KIND_NAMES{"Blade", "Mail", "Ring", "Charm"};
inline constexpr std::array<const char*, 4> RARITY_NAMES{"Normal", "Magic", "Rare", "Unique"};
inline constexpr std::array<Color, 4> RARITY_COLORS{
    pal::bone, Color{122, 165, 240, 255}, pal::gold, Color{240, 138, 72, 255}
};
inline constexpr std::array<int, 4> ITEM_W{2, 2, 1, 1};
inline constexpr std::array<int, 4> ITEM_H{3, 2, 1, 2};
inline constexpr std::array<const char*, 6> ORB_NAMES{
    "Transmutation", "Alteration", "Alchemy", "Chaos", "Chromatic", "Fusing"
};
inline constexpr std::array<const char*, 6> ORB_DESC{
    "Normal -> Magic",
    "Reroll Magic mods",
    "Normal -> Rare",
    "Reroll Rare mods",
    "Recolor sockets",
    "Reroll socket links"
};
inline constexpr std::array<const char*, 7> GEM_NAMES{
    "Cleave", "Fireball", "Frost Nova", "Added Fire", "Faster Attacks", "Multi-Projectile", "Area Burst"
};
inline constexpr std::array<const char*, 7> GEM_TAGS_SHORT{
    "CL", "FB", "FN", "+F", "FA", "MP", "AB"
};
// Colors: 0=Red(STR), 1=Green(DEX), 2=Blue(INT)
inline constexpr std::array<int, 7> GEM_COLORS{0, 2, 2, 0, 1, 1, 2};
inline constexpr std::array<Color, 3> SOCKET_COLORS{
    pal::crimson, pal::jade, Color{102, 165, 245, 255}
};
inline constexpr std::array<const char*, 4> STAT_NAMES{"HP", "ATK", "DEF", "SPD"};
inline constexpr std::array<const char*, 3> ATTR_NAMES{"STR", "DEX", "INT"};

enum SkillTag : unsigned { TagAttack = 1, TagSpell = 2, TagProj = 4, TagArea = 8 };
inline constexpr std::array<unsigned, 7> GEM_TAGS{
    TagAttack | TagArea,          // Cleave
    TagSpell | TagProj | TagArea, // Fireball
    TagSpell | TagArea,           // Frost Nova
    TagAttack | TagSpell,         // Added Fire
    TagAttack | TagSpell,         // Faster Attacks/Cast
    TagProj,                      // Multi-Projectile
    TagArea                       // Area Burst
};

struct Affix {
    int stat = 1; // 0=HP, 1=ATK, 2=DEF, 3=SPD
    int mode = 0; // 0=Flat, 1=Increased%, 2=More%
    int value = 1;
};

struct Gear {
    int kind = 0;     // 0=Blade, 1=Mail, 2=Ring, 3=Charm
    int rarity = 0;   // 0=Normal, 1=Magic, 2=Rare, 3=Unique
    int x = 0, y = 0; // position in 10x6 pack
    int implicit = 1; // base tier 1..4
    bool equipped = false;
    std::vector<Affix> affixes;
    std::array<int, 7> colors = GEM_COLORS;
    std::array<int, 7> gems{-1, -1, -1, -1, -1, -1, -1};
    int links = 63; // bitmask of links between sockets i and i+1 (0..5)
};

struct CastProfile {
    int skill = 0; // 0=Cleave, 1=Fireball, 2=Frost Nova
    int damage = 5;
    int count = 1;
    float radius = 34.0f;
    float range = 36.0f;
    float interval = 0.44f;
    float speedMul = 1.0f;
    bool fire = false;
    bool cold = false;
    bool multiProj = false;
    bool areaBurst = false;
    bool fallbackBasic = false;
};

struct ItemCompare {
    bool canEquip = true;
    int reqAttr = 0;
    int reqNeed = 0;
    int reqHave = 0;
    std::array<int, 4> deltaStats{};
    std::vector<std::string> lostGems;
};

struct PlayerStats {
    int hp = 36, maxHp = 36, atk = 6, def = 2;
    float spd = 72.0f;
    int level = 1, exp = 0;
    int flasks = 3, maxFlasks = 3;
    int coins = 12, materials = 3, herbs = 0, seals = 0;

    bool gainXp(int xp) {
        bool leveled = false;
        exp += xp;
        while (exp >= level * 12) {
            exp -= level * 12;
            ++level;
            maxHp += 4;
            hp = maxHp;
            leveled = true;
        }
        return leveled;
    }
};

struct BuildSystem {
    std::mt19937 rng{std::random_device{}()};
    std::vector<Gear> items;
    std::array<int, 6> orbs{2, 2, 1, 1, 1, 1};
    std::array<int, 7> looseGems{};
    int passiveMask = 1; // bit 0 = Exile origin
    int chosenSkill = 0; // 0=Cleave, 1=Fireball, 2=Frost Nova

    inline static constexpr std::array<const char*, 7> NODE_NAMES{
        "Exile", "Iron Hand", "Hard Edge", "Executioner", "Roadworn", "Fleet Foot", "Stone Skin"
    };
    inline static constexpr std::array<const char*, 7> NODE_DESC{
        "Origin (+1 all)", "+3 ATK, +2 STR", "+25% Inc ATK, +2 STR", "+20% More ATK, +2 STR",
        "+12 Max HP, +2 INT", "+15% Inc SPD, +2 DEX", "+3 DEF, +2 INT"
    };
    inline static constexpr std::array<Affix, 7> NODE_BONUSES{{
        {0, 0, 0}, {1, 0, 3}, {1, 1, 25}, {1, 2, 20}, {0, 0, 12}, {3, 1, 15}, {2, 0, 3}
    }};
    inline static constexpr std::array<std::array<int, 2>, 7> NODE_EDGES{{
        {0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 0}, {0, 5}, {0, 6}
    }};

    BuildSystem() { resetStarter(); }

    void resetStarter() {
        items.clear();
        orbs = {2, 2, 1, 1, 1, 1};
        looseGems = {0, 0, 0, 0, 1, 0, 1}; // Loose Faster Attacks & Area Burst ready to test early!
        passiveMask = 1;
        chosenSkill = 0;

        // Starter Watch Blade with Cleave, Fireball, Frost Nova, and Added Fire linked!
        Gear blade;
        blade.kind = 0;
        blade.rarity = 0;
        blade.implicit = 1;
        blade.equipped = true;
        blade.colors = {0, 2, 2, 0, 1, 1, 2};
        blade.gems = {0, 1, 2, 3, -1, -1, -1}; // Cleave, Fireball, Frost Nova, Added Fire
        blade.links = 63; // all 7 sockets linked so swaps work smoothly
        items.push_back(blade);

        // Starter Watch Mail (empty sockets so player can customize)
        Gear mail;
        mail.kind = 1;
        mail.rarity = 0;
        mail.implicit = 1;
        mail.equipped = true;
        mail.colors = {0, 1, 2, 0, 1, 2, 0};
        mail.gems = {-1, -1, -1, -1, -1, -1, -1};
        mail.links = 63;
        items.push_back(mail);
    }

    int roll(int low, int high) { return std::uniform_int_distribution<int>(low, high)(rng); }

    void reroll(Gear& g) {
        g.affixes.clear();
        if (g.rarity == 0) return;
        if (g.rarity == 3) {
            static constexpr std::array<std::array<Affix, 2>, 4> sigs{{
                {{{1, 2, 20}, {3, 1, 12}}},
                {{{2, 2, 22}, {0, 0, 8}}},
                {{{0, 2, 18}, {1, 0, 4}}},
                {{{3, 2, 15}, {0, 0, 6}}}
            }};
            g.affixes.assign(sigs[g.kind].begin(), sigs[g.kind].end());
            return;
        }
        const int total = (g.rarity == 1) ? roll(1, 2) : roll(4, 6);
        int prefixes = (g.rarity == 1) ? roll(std::max(0, total - 1), 1) : roll(std::max(1, total - 3), 3);
        for (int side = 0; side < 2; ++side) {
            std::array<int, 4> pool{0, 1, 2, 3};
            std::shuffle(pool.begin(), pool.end(), rng);
            int count = side ? (total - prefixes) : prefixes;
            for (int j = 0; j < count; ++j) {
                int val = side ? roll(8, 22) : ((pool[j] == 0) ? roll(3, 8) : roll(1, 4));
                g.affixes.push_back({pool[j], side, val});
            }
        }
    }

    Gear generate(int rarity, int forcedKind = -1) {
        Gear g;
        g.kind = (forcedKind >= 0) ? forcedKind : roll(0, 3);
        g.rarity = rarity;
        g.implicit = (rarity == 3) ? std::array{2, 3, 4, 4}[g.kind] : roll(1, 4);
        if (g.kind < 2) {
            g.links = (rarity >= 2) ? 63 : roll(15, 63);
        }
        reroll(g);
        return g;
    }

    static const char* baseName(const Gear& g) {
        if (g.rarity == 3) {
            return std::array{"Last Oath", "Vesper Shroud", "Ember Knot", "Marsh Star"}[g.kind];
        }
        static constexpr const char* names[4][4] = {
            {"Watch Knife", "Ash Sabre", "Grave Maul", "Glass Wand"},
            {"Watch Plate", "Scout Leather", "Ward Weave", "River Mail"},
            {"Iron Band", "Heath Band", "Ash Ring", "Crown Ring"},
            {"Path Charm", "Road Token", "Reed Charm", "Star Charm"}
        };
        return names[g.kind][std::clamp(g.implicit - 1, 0, 3)];
    }

    static std::string affixText(const Affix& a) {
        if (a.mode == 0) return TextFormat("+%d %s", a.value, STAT_NAMES[a.stat]);
        if (a.mode == 1) return TextFormat("+%d%% Inc %s", a.value, STAT_NAMES[a.stat]);
        return TextFormat("+%d%% More %s", a.value, STAT_NAMES[a.stat]);
    }

    struct Req { int attr; int amount; };
    static Req requirement(const Gear& g) {
        if (g.kind >= 2) return {0, 0};
        constexpr int types[2][4] = {{1, 0, 0, 2}, {0, 1, 2, 0}};
        constexpr int mins[2][4]  = {{1, 2, 4, 3}, {2, 2, 3, 1}};
        return {types[g.kind][std::clamp(g.implicit - 1, 0, 3)], mins[g.kind][std::clamp(g.implicit - 1, 0, 3)]};
    }

    int attribute(int idx, int level) const {
        const unsigned affinity = std::array{0b0001110u, 0b0100000u, 0b1010000u}[idx];
        return 1 + level + std::popcount(unsigned(passiveMask) & affinity);
    }

    int worn(int kind) const {
        for (int i = 0; i < int(items.size()); ++i)
            if (items[i].equipped && items[i].kind == kind) return i;
        return -1;
    }

    int grade(int kind) const {
        int i = worn(kind);
        return (i < 0) ? 0 : items[i].implicit;
    }

    bool fits(const Gear& g, int px, int py, int ignore = -1) const {
        if (px < 0 || py < 0 || px + ITEM_W[g.kind] > 10 || py + ITEM_H[g.kind] > 6) return false;
        for (int i = 0; i < int(items.size()); ++i) {
            if (i == ignore || items[i].equipped) continue;
            const auto& h = items[i];
            if (px < h.x + ITEM_W[h.kind] && h.x < px + ITEM_W[g.kind] &&
                py < h.y + ITEM_H[h.kind] && h.y < py + ITEM_H[g.kind]) {
                return false;
            }
        }
        return true;
    }

    bool pack(Gear& g, int ignore = -1) const {
        for (int y = 0; y < 6; ++y)
            for (int x = 0; x < 10; ++x)
                if (fits(g, x, y, ignore)) { g.x = x; g.y = y; g.equipped = false; return true; }
        return false;
    }

    bool take(Gear g) {
        if (!pack(g)) return false;
        items.push_back(std::move(g));
        return true;
    }

    bool equip(int i, int level) {
        if (i < 0 || i >= int(items.size())) return false;
        auto& g = items[i];
        if (g.equipped) return pack(g, i);
        auto req = requirement(g);
        if (attribute(req.attr, level) < req.amount) return false;
        int old = worn(g.kind);
        if (old >= 0) {
            items[old].equipped = false;
            items[old].x = g.x;
            items[old].y = g.y;
        }
        g.equipped = true;
        return true;
    }

    bool craft(int i, int orb) {
        if (i < 0 || i >= int(items.size()) || orb < 0 || orb >= 6 || orbs[orb] <= 0) return false;
        auto& g = items[i];
        if (orb >= 4 && g.kind >= 2) return false;
        if (orb < 4) {
            constexpr std::array<int, 4> need{0, 1, 0, 2}, result{1, 1, 2, 2};
            if (g.rarity != need[orb]) return false;
            g.rarity = result[orb];
            reroll(g);
        } else if (orb == 4) {
            for (int j = 0; j < 7; ++j) {
                g.colors[j] = roll(0, 2);
                int gem = g.gems[j];
                if (gem >= 0 && GEM_COLORS[gem] != g.colors[j]) {
                    ++looseGems[gem];
                    g.gems[j] = -1;
                }
            }
        } else {
            g.links = roll(0, 63);
        }
        --orbs[orb];
        return true;
    }

    bool socket(int itemIdx, int slot, int gem) {
        if (itemIdx < 0 || itemIdx >= int(items.size()) || slot < 0 || slot >= 7 || gem < -1 || gem >= 7) return false;
        auto& g = items[itemIdx];
        if (g.kind >= 2) return false;
        if (gem >= 0 && (g.colors[slot] != GEM_COLORS[gem] || looseGems[gem] <= 0)) return false;
        if (g.gems[slot] >= 0) ++looseGems[g.gems[slot]];
        g.gems[slot] = gem;
        if (gem >= 0) --looseGems[gem];
        return true;
    }

    bool salvage(int idx) {
        if (idx < 0 || idx >= int(items.size()) || items[idx].equipped) return false;
        for (int gem : items[idx].gems) if (gem >= 0) ++looseGems[gem];
        items.erase(items.begin() + idx);
        return true;
    }

    bool adjacent(int node) const {
        for (auto [a, b] : NODE_EDGES)
            if ((a == node && (passiveMask & (1 << b))) || (b == node && (passiveMask & (1 << a)))) return true;
        return false;
    }

    int points(int level) const {
        return level + 1 - int(std::popcount(unsigned(passiveMask)));
    }

    bool allocate(int node, int level) {
        if (node <= 0 || node >= 7 || !adjacent(node) || (passiveMask & (1 << node)) || points(level) <= 0) return false;
        passiveMask |= (1 << node);
        return true;
    }

    std::array<int, 4> stats(int level, std::array<int, 4> ranks, const std::vector<Gear>* overrideItems = nullptr) const {
        const auto& src = overrideItems ? *overrideItems : items;
        std::array<int, 4> result{42 + (level - 1) * 5 + ranks[0] * 6, 7 + ranks[1], 2 + ranks[2], 72 + ranks[3] * 4};
        std::array<std::vector<StatMod>, 4> mods;
        auto add = [&](Affix a) { mods[a.stat].push_back({static_cast<ModType>(a.mode), double(a.value)}); };
        for (const auto& g : src) {
            if (!g.equipped) continue;
            int impStat = std::array{1, 2, 0, 3}[g.kind];
            int impVal = (g.kind == 2) ? g.implicit * 3 : g.implicit;
            add({impStat, 0, impVal});
            for (const auto& a : g.affixes) add(a);
        }
        for (int i = 1; i < 7; ++i)
            if (passiveMask & (1 << i)) add(NODE_BONUSES[i]);
        for (int i = 0; i < 4; ++i)
            result[i] = int(std::floor(evalFinalStat(result[i], mods[i]) + 1e-8));
        return result;
    }

    ItemCompare compareItem(int idx, int level, std::array<int, 4> ranks) const {
        ItemCompare cmp;
        if (idx < 0 || idx >= int(items.size())) return cmp;
        const auto& cand = items[idx];
        auto req = requirement(cand);
        cmp.reqAttr = req.attr;
        cmp.reqNeed = req.amount;
        cmp.reqHave = attribute(req.attr, level);
        cmp.canEquip = cand.equipped || (cmp.reqHave >= cmp.reqNeed);

        auto curStats = stats(level, ranks);
        std::vector<Gear> sim = items;
        if (cand.equipped) {
            sim[idx].equipped = false;
        } else {
            int old = worn(cand.kind);
            if (old >= 0) {
                sim[old].equipped = false;
                for (int s = 0; s < 7; ++s) {
                    int gm = items[old].gems[s];
                    if (gm >= 0) cmp.lostGems.push_back(GEM_NAMES[gm]);
                }
            }
            sim[idx].equipped = true;
        }
        auto nextStats = stats(level, ranks, &sim);
        for (int k = 0; k < 4; ++k) cmp.deltaStats[k] = nextStats[k] - curStats[k];
        return cmp;
    }

    void sync(PlayerStats& p, std::array<int, 4> ranks) const {
        auto v = stats(p.level, ranks);
        p.maxHp = v[0];
        p.atk = v[1];
        p.def = v[2];
        p.spd = float(v[3]);
        p.hp = std::clamp(p.hp, 0, p.maxHp);
    }

    CastProfile resolve(int atk) const {
        CastProfile c;
        c.damage = atk;
        for (const auto& g : items) {
            if (!g.equipped || g.kind >= 2) continue;
            for (int i = 0; i < 7; ++i) {
                if (g.gems[i] != chosenSkill) continue;
                c.skill = chosenSkill;
                c.fire = (c.skill == 1);
                c.cold = (c.skill == 2);
                c.radius = std::array{34.0f, 22.0f, 52.0f}[c.skill];
                c.range  = std::array{38.0f, 175.0f, 52.0f}[c.skill];
                c.interval = std::array{0.42f, 0.62f, 0.78f}[c.skill];

                int lo = i, hi = i;
                while (lo > 0 && (g.links & (1 << (lo - 1)))) --lo;
                while (hi < 6 && (g.links & (1 << hi))) ++hi;
                unsigned linked = 0;
                for (int j = lo; j <= hi; ++j) {
                    int gem = g.gems[j];
                    if (gem >= 3 && (GEM_TAGS[gem] & GEM_TAGS[c.skill])) {
                        linked |= (1u << gem);
                    }
                }
                if (linked & (1u << 3)) { c.fire = true; c.damage += 3; }
                if (linked & (1u << 4)) { c.interval /= 1.3f; c.speedMul = 1.3f; }
                if (linked & (1u << 5)) { c.count = 3; c.multiProj = true; c.damage = std::max(2, c.damage * 75 / 100); }
                if (linked & (1u << 6)) { c.radius *= 1.45f; c.range *= 1.15f; c.areaBurst = true; }
                if (c.skill == 0) {
                    if (grade(0) == 1) c.interval *= 0.88f;
                    if (grade(0) == 3) { c.interval *= 1.15f; c.damage += 3; }
                }
                return c;
            }
        }
        // Fallback basic swing if chosen active gem isn't socketed in worn gear
        c.skill = 0;
        c.fallbackBasic = true;
        c.radius = 28.0f;
        c.range = 32.0f;
        c.interval = 0.44f;
        return c;
    }
};

} // namespace hg
