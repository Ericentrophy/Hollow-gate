#pragma once
// Painterly pixel-art sprite bank for tactical enemies and bosses.
// Includes 4 distinct enemy silhouettes (Shield Guard, Rift Archer, Rift Stalker,
// Ash Cultist) and 4 Boss sprites (Briarhollow Colossus, Bear-Pelt Captain Vael,
// Crystal Rift Wyrm, and The Royal Warden).

#include "art/Palette.hpp"
#include "art/PixelMap.hpp"

namespace hg {

enum class EnemyKind : int {
    ShieldGuard = 0,
    RiftArcher = 1,
    RiftStalker = 2,
    AshCultist = 3,
    BossColossus = 4, // World Boss on Greyneedle Ridge (moss-draped skull titan)
    BossCaptain = 5,  // Floor 1 Boss (bear-pelt vanguard)
    BossWyrm = 6,     // Floor 2 Boss (crystal-hearted wyrm)
    BossWarden = 7    // Floor 3 Final Boss (Royal Gate Warden)
};

struct MonsterAtlas {
    std::array<Texture2D, 8> sprites{};
    std::array<Vector2, 8> anchors{}; // foot center inside texture
    bool loaded = false;

    static void paintGuard(PixelCanvas& c) {
        // 32x34 Shield Guard: steel helm, crimson plume, tower shield on left, broadsword
        c.ellipse(16, 30, 8, 3, {16, 12, 22, 110});
        // Legs & armored greaves
        c.rect(11, 22, 4, 8, pal::iron);
        c.rect(17, 22, 4, 8, pal::stoneDk);
        c.rect(11, 28, 4, 2, pal::boots);
        c.rect(17, 28, 4, 2, pal::boots);
        // Tabard & cuirass
        c.rect(10, 12, 12, 11, pal::stoneA);
        c.rect(11, 13, 10, 9, pal::stoneB);
        c.rect(13, 15, 6, 8, pal::rust);
        c.rect(10, 19, 12, 2, pal::belt);
        // Helmet & visor
        c.ellipse(16, 9, 5, 4.5f, pal::stoneB);
        c.rect(13, 9, 6, 2, pal::outline);
        c.set(14, 10, pal::amber);
        c.set(17, 10, pal::amber);
        c.rect(15, 3, 2, 3, pal::crimson); // crest
        // Broadsword on right
        c.rect(23, 10, 2, 11, pal::stoneHi);
        c.rect(24, 11, 1, 9, pal::bone);
        c.rect(21, 19, 6, 2, pal::gold);
        // Heavy tower shield on left
        c.stoneBlock(4, 12, 8, 13, pal::stoneDk, pal::iron, pal::stoneHi, 11);
        c.rect(7, 14, 2, 8, pal::gold);
        c.addOutline();
    }

    static void paintArcher(PixelCanvas& c) {
        // 30x32 Hooded Rift Archer with glowing violet bolts
        c.ellipse(15, 29, 7, 2.5f, {16, 12, 22, 105});
        c.rect(11, 21, 3, 8, pal::trousers);
        c.rect(16, 21, 3, 8, pal::trousers);
        // Leather cloak & hood
        c.leafCluster(15, 16, 6.2f, pal::leafDeep, pal::leafDark, pal::leafMid, pal::leafLight, 22);
        c.rect(12, 12, 6, 9, pal::woodMid);
        c.ellipse(15, 9, 4.5f, 4.2f, pal::leafDark);
        c.rect(12, 8, 6, 3, pal::hoodInner);
        c.set(13, 9, pal::violet);
        c.set(16, 9, pal::violet);
        // Recurve bow / crossbow
        c.rect(19, 10, 2, 13, pal::woodLight);
        c.rect(20, 9, 2, 3, pal::woodHi);
        c.rect(20, 21, 2, 3, pal::woodHi);
        c.rect(17, 15, 7, 2, pal::violet);
        c.set(24, 15, pal::bone);
        c.addOutline();
    }

    static void paintStalker(PixelCanvas& c) {
        // 30x28 Crouched Rift Hound / Stalker with glowing violet spines
        c.ellipse(15, 24, 9, 3, {16, 12, 22, 110});
        // Hind & fore legs
        c.rect(6, 17, 3, 7, pal::hoodInner);
        c.rect(11, 18, 3, 6, pal::vestShade);
        c.rect(19, 17, 3, 7, pal::vest);
        // Muscular body & ruff
        c.ellipse(14, 15, 8.5f, 4.5f, pal::vestShade);
        c.ellipse(18, 13, 5.5f, 4.5f, pal::violetDk);
        // Fanged wolf head
        c.ellipse(22, 12, 4.5f, 3.5f, pal::vest);
        c.set(23, 11, pal::frost);
        c.set(25, 14, pal::bone);
        // Glowing rift spines
        c.rect(11, 8, 2, 4, pal::violet);
        c.rect(15, 7, 2, 4, pal::frost);
        c.rect(8, 10, 2, 3, pal::violet);
        c.addOutline();
    }

    static void paintCultist(PixelCanvas& c) {
        // 30x32 Ash Cultist with crimson robe & ember staff
        c.ellipse(15, 29, 7, 2.5f, {16, 12, 22, 105});
        c.rect(10, 14, 10, 15, pal::rust);
        c.rect(12, 15, 6, 13, pal::crimson);
        c.rect(13, 18, 4, 10, pal::gold);
        // Hooded head
        c.ellipse(15, 9, 4.5f, 4.5f, pal::rust);
        c.rect(12, 8, 6, 3, pal::outline);
        c.set(13, 9, pal::amber);
        c.set(16, 9, pal::amber);
        // Ember staff
        c.rect(22, 6, 2, 23, pal::woodDark);
        c.ellipse(23, 5, 3, 3, pal::amberGlow);
        c.set(23, 5, pal::bone);
        c.addOutline();
    }

    static void paintColossus(PixelCanvas& c) {
        // 58x60 Briarhollow Moss Colossus (inspired by Image 10)
        c.ellipse(29, 55, 18, 5, {16, 12, 22, 120});
        // Heavy pillar legs
        c.stoneBlock(16, 39, 9, 16, pal::stoneDk, pal::stoneA, pal::leafMid, 31);
        c.stoneBlock(33, 39, 9, 16, pal::stoneDk, pal::stoneA, pal::leafMid, 32);
        // Massive mossy hunched torso
        c.leafCluster(26, 24, 14.5f, pal::leafDeep, pal::hood, pal::leafMid, pal::leafTip, 33);
        c.leafCluster(19, 19, 10.5f, pal::leafDeep, pal::leafDark, pal::leafLight, pal::leafTip, 34);
        c.leafCluster(34, 21, 10.0f, pal::leafDeep, pal::stoneDk, pal::leafMid, pal::leafLight, 35);
        // Stone collar & skull face
        c.stoneBlock(24, 14, 14, 6, pal::stoneDk, pal::stoneB, pal::boneDim, 36);
        c.ellipse(34, 21, 6.5f, 6.0f, pal::boneDim);
        c.ellipse(34, 20, 5.0f, 4.5f, pal::bone);
        c.rect(31, 19, 2, 2, pal::outline);
        c.rect(35, 19, 2, 2, pal::outline);
        c.set(32, 19, pal::amber);
        c.set(36, 19, pal::amber);
        c.rect(31, 24, 6, 2, pal::outline);
        // Banded heavy right arm + hooked left claw
        c.stoneBlock(10, 25, 8, 14, pal::leafDeep, pal::stoneB, pal::leafLight, 37);
        c.rect(10, 39, 8, 7, pal::boneDim);
        c.rect(40, 29, 8, 10, pal::woodDark);
        c.rect(45, 37, 5, 5, pal::stoneB);
        c.rect(47, 34, 3, 4, pal::bone);
        c.addOutline();
    }

    static void paintCaptain(PixelCanvas& c) {
        // 52x54 Bear-Pelt Champion Captain Vael (inspired by Image 8)
        c.ellipse(26, 50, 15, 4.5f, {16, 12, 22, 120});
        // Heavy boots & legs
        c.rect(16, 36, 7, 14, pal::boots);
        c.rect(28, 36, 7, 14, pal::boots);
        // Torso & royal tabard
        c.stoneBlock(14, 19, 24, 18, pal::stoneDk, pal::iron, pal::stoneB, 41);
        c.rect(21, 20, 10, 17, pal::frostDk);
        c.rect(23, 21, 6, 15, pal::gold);
        // Steel pauldrons
        c.ellipse(12, 22, 6, 5.5f, pal::stoneB);
        c.ellipse(39, 22, 6, 5.5f, pal::stoneB);
        c.set(11, 20, pal::bone);
        c.set(38, 20, pal::bone);
        // Bear pelt hood & fiery beard
        c.leafCluster(26, 10, 9.5f, pal::woodDark, pal::woodMid, pal::woodLight, pal::woodHi, 42);
        c.rect(22, 10, 8, 4, pal::outline);
        c.set(24, 11, pal::amber);
        c.set(27, 11, pal::amber);
        c.ellipse(26, 18, 5, 5, pal::rust);
        c.ellipse(26, 19, 3, 4, pal::amberGlow);
        // Greataxe in right hand
        c.rect(4, 24, 3, 22, pal::woodDark);
        c.stoneBlock(1, 34, 8, 9, pal::stoneDk, pal::stoneB, pal::bone, 43);
        c.addOutline();
    }

    static void paintWyrm(PixelCanvas& c) {
        // 56x58 Crystal-Hearted Rift Wyrm (inspired by Images 11 & 12)
        c.ellipse(28, 53, 17, 4.5f, {16, 12, 22, 120});
        // Tattered wings
        c.leafCluster(13, 19, 10.0f, pal::violetDk, pal::woodMid, pal::woodLight, pal::woodHi, 51);
        c.leafCluster(43, 17, 11.0f, pal::violetDk, pal::woodMid, pal::woodLight, pal::woodHi, 52);
        // Serpentine pale-ivory & plum body + tail
        c.ellipse(28, 35, 9, 14, pal::boneDim);
        c.ellipse(28, 33, 7, 12, pal::bone);
        c.ellipse(22, 46, 8, 5, pal::boneDim);
        c.ellipse(36, 48, 6, 4, pal::woodMid);
        // Glowing cyan heart crystal & tail crystal
        c.ellipse(28, 30, 4.5f, 5.5f, pal::frostDk);
        c.ellipse(28, 29, 3.0f, 4.0f, pal::frost);
        c.set(28, 28, pal::bone);
        c.ellipse(41, 45, 3.5f, 4.5f, pal::frost);
        // Dragon head + horns
        c.ellipse(24, 16, 7, 5, pal::bone);
        c.rect(19, 8, 2, 6, pal::violet);
        c.rect(28, 8, 2, 6, pal::violet);
        c.set(22, 15, pal::frost);
        c.set(26, 15, pal::frost);
        c.addOutline();
    }

    static void paintWarden(PixelCanvas& c) {
        // 64x66 The Royal Warden (Final Boss): gilded royal armor, crimson-plum cape,
        // cold cyan crystal crown/core, towering greatsword
        c.ellipse(32, 61, 19, 5, {16, 12, 22, 130});
        // Billowing tattered royal cloak
        c.leafCluster(32, 36, 17.5f, pal::hoodInner, pal::violetDk, pal::rust, pal::crimson, 61);
        // Armored legs
        c.stoneBlock(21, 42, 8, 18, pal::stoneDk, pal::iron, pal::gold, 62);
        c.stoneBlock(35, 42, 8, 18, pal::stoneDk, pal::iron, pal::gold, 63);
        // Royal chestplate + glowing cyan gate core
        c.stoneBlock(19, 20, 26, 22, pal::stoneDk, pal::stoneA, pal::gold, 64);
        c.rect(25, 22, 14, 18, pal::iron);
        c.ellipse(32, 29, 5, 6, pal::frostDk);
        c.ellipse(32, 29, 3, 4, pal::frost);
        c.set(32, 28, pal::bone);
        // Gilded pauldrons with crystal spikes
        c.stoneBlock(11, 18, 9, 9, pal::woodDark, pal::gold, pal::uiGoldLt, 65);
        c.stoneBlock(44, 18, 9, 9, pal::woodDark, pal::gold, pal::uiGoldLt, 66);
        c.rect(13, 12, 3, 7, pal::frost);
        c.rect(48, 12, 3, 7, pal::frost);
        // Crowned helm
        c.stoneBlock(25, 8, 14, 12, pal::stoneDk, pal::stoneB, pal::gold, 67);
        c.rect(26, 4, 2, 5, pal::gold);
        c.rect(31, 2, 2, 7, pal::gold);
        c.rect(36, 4, 2, 5, pal::gold);
        c.rect(27, 13, 10, 2, pal::outline);
        c.set(29, 13, pal::frost);
        c.set(34, 13, pal::frost);
        // Towering royal greatsword held diagonally/right
        c.rect(51, 10, 4, 34, pal::stoneB);
        c.rect(52, 11, 2, 32, pal::frost);
        c.rect(47, 41, 12, 3, pal::gold);
        c.rect(52, 44, 2, 7, pal::woodDark);
        c.addOutline();
    }

    void build() {
        if (loaded) return;
        struct Spec { int w, h; float ax, ay; void (*fn)(PixelCanvas&); };
        static constexpr std::array<Spec, 8> specs{{
            {32, 34, 16, 30, paintGuard},
            {30, 32, 15, 29, paintArcher},
            {30, 28, 15, 24, paintStalker},
            {30, 32, 15, 29, paintCultist},
            {58, 60, 29, 55, paintColossus},
            {52, 54, 26, 50, paintCaptain},
            {56, 58, 28, 53, paintWyrm},
            {64, 66, 32, 61, paintWarden},
        }};
        for (int i = 0; i < 8; ++i) {
            PixelCanvas pc(specs[i].w, specs[i].h);
            specs[i].fn(pc);
            sprites[i] = pc.upload();
            anchors[i] = {specs[i].ax, specs[i].ay};
        }
        loaded = true;
    }

    void unload() {
        if (!loaded) return;
        for (auto& t : sprites) if (t.id) UnloadTexture(t);
        loaded = false;
    }

    void draw(EnemyKind kind, Vector2 feet, bool flipX, float hurtFlash, float scale = 1.0f, Color tint = WHITE) const {
        int idx = int(kind);
        const Texture2D& tex = sprites[idx];
        Vector2 anc = anchors[idx];
        if (hurtFlash > 0.0f) tint = {255, 160, 160, tint.a};

        Rectangle src{0.0f, 0.0f, flipX ? -float(tex.width) : float(tex.width), float(tex.height)};
        Rectangle dst{
            std::round(feet.x) - anc.x * scale,
            std::round(feet.y) - anc.y * scale,
            float(tex.width) * scale,
            float(tex.height) * scale
        };
        DrawTexturePro(tex, src, dst, {0.0f, 0.0f}, 0.0f, tint);
    }
};

} // namespace hg
