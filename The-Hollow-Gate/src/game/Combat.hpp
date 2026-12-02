#pragma once
// Tactical ARPG combat simulation:
// - Distinct enemy behaviors (Shield Guard flank exposure, Rift Archer telegraphed sightline,
//   Rift Stalker pounce & rift puddle, Ash Cultist mortar ring)
// - Multi-phase Bosses (Briarhollow Colossus, Capt. Vael, Crystal Wyrm, Royal Warden + Conduits)
// - Player skills (Cleave, Fireball, Frost Nova) transformed visibly by linked support gems
// - World loot drops with sparkle & hover labels, floating combat text, and hit-stop.

#include "art/MonsterArt.hpp"
#include "audio/Synth.hpp"
#include "entity/Hero.hpp"
#include "game/Build.hpp"
#include "world/Camera.hpp"
#include "world/Dungeon.hpp"
#include "world/Map.hpp"

namespace hg {

enum class EnemyAiState { Idle, Chase, Windup, Recover };

struct Enemy {
    EnemyKind kind = EnemyKind::ShieldGuard;
    Vector2 pos{};
    Vector2 vel{};
    Vector2 facing{0.0f, 1.0f};
    Vector2 teleTarget{};
    EnemyAiState ai = EnemyAiState::Idle;

    int hp = 24, maxHp = 24, atk = 5, def = 1, xp = 6;
    float speed = 42.0f;
    float aggroRange = 128.0f; // <= 130 px so foes appear cleanly on screen first!
    float attackRange = 30.0f;
    float stateTimer = 0.0f;
    float cooldown = 0.0f;
    float hurtFlash = 0.0f;
    float igniteTimer = 0.0f;
    float chillTimer = 0.0f;
    bool hitFired = false;
    bool isBoss = false;
    bool isRidgeBoss = false;
    bool isConduit = false;
    int phase = 1;
    std::string bossName;
};

struct Projectile {
    bool fromPlayer = true;
    bool fire = false;
    bool frost = false;
    Vector2 pos{};
    Vector2 vel{};
    float radius = 5.0f;
    float blastRadius = 20.0f;
    float life = 1.6f;
    int damage = 5;
};

struct GroundHazard {
    bool isPlayerNova = false;
    bool isFire = false;
    bool isFrost = false;
    Vector2 pos{};
    float radius = 24.0f;
    float timer = 0.0f;
    float maxTime = 0.6f;
    int damage = 4;
    bool triggered = false;
};

struct LootDrop {
    enum class Kind { Coins, Material, Herb, Seal, GearItem, Orb, Gem };
    Kind kind = Kind::Coins;
    Vector2 pos{};
    int amount = 1;
    int subIndex = 0; // orb or gem index
    Gear gear{};
    float bobOffset = 0.0f;
};

struct Particle {
    Vector2 pos{}, vel{};
    Color color{};
    float life = 0.3f, maxLife = 0.3f;
    float size = 2.0f;
};

struct FloatText {
    Vector2 pos{};
    std::string text;
    Color color{};
    float life = 0.7f;
};

struct CombatWorld {
    std::vector<Enemy> enemies;
    std::vector<Projectile> projectiles;
    std::vector<GroundHazard> hazards;
    std::vector<LootDrop> drops;
    std::vector<Particle> particles;
    std::vector<FloatText> texts;

    float attackCooldown = 0.0f;
    float hitStop = 0.0f;
    int targetEnemyIdx = -1; // click-to-attack chase target
    bool dungeonBossKilled = false;

    void clearTransient() {
        projectiles.clear();
        hazards.clear();
        particles.clear();
        texts.clear();
        targetEnemyIdx = -1;
        hitStop = 0.0f;
        attackCooldown = 0.0f;
    }

    void spawnParticles(Vector2 p, Color c, int count, float spd = 65.0f) {
        for (int i = 0; i < count; ++i) {
            float a = float(GetRandomValue(0, 628)) / 100.0f;
            float s = float(GetRandomValue(int(spd * 0.3f), int(spd)));
            float lf = 0.18f + float(GetRandomValue(0, 18)) / 100.0f;
            particles.push_back({p, {std::cos(a) * s, std::sin(a) * s}, c, lf, lf, float(GetRandomValue(1, 3))});
        }
    }

    void addFloatText(Vector2 p, const std::string& txt, Color c) {
        texts.push_back({{p.x, p.y - 22.0f}, txt, c, 0.75f});
    }

    static Enemy makeEnemy(EnemyKind k, Vector2 pos, int scaleLv = 1, bool swift = false, bool armored = false) {
        Enemy e;
        e.kind = k;
        e.pos = pos;
        switch (k) {
            case EnemyKind::ShieldGuard:
                e.hp = e.maxHp = 16 + scaleLv * 4; e.atk = 4 + scaleLv; e.def = 1; e.speed = 38.0f;
                e.attackRange = 30.0f; e.aggroRange = 122.0f; e.xp = 6; break;
            case EnemyKind::RiftArcher:
                e.hp = e.maxHp = 13 + scaleLv * 3; e.atk = 3 + scaleLv; e.def = 0; e.speed = 36.0f;
                e.attackRange = 148.0f; e.aggroRange = 130.0f; e.xp = 6; break;
            case EnemyKind::RiftStalker:
                e.hp = e.maxHp = 14 + scaleLv * 3; e.atk = 3 + scaleLv; e.def = 0; e.speed = 56.0f;
                e.attackRange = 54.0f; e.aggroRange = 128.0f; e.xp = 5; break;
            case EnemyKind::AshCultist:
                e.hp = e.maxHp = 16 + scaleLv * 4; e.atk = 4 + scaleLv; e.def = 1; e.speed = 32.0f;
                e.attackRange = 135.0f; e.aggroRange = 128.0f; e.xp = 7; break;
            case EnemyKind::BossColossus:
                e.hp = e.maxHp = 90; e.atk = 6; e.def = 1; e.speed = 34.0f;
                e.attackRange = 52.0f; e.aggroRange = 130.0f; e.xp = 28;
                e.isBoss = true; e.isRidgeBoss = true; e.bossName = "Briarhollow Colossus"; break;
            case EnemyKind::BossCaptain:
                e.hp = e.maxHp = 65; e.atk = 5; e.def = 1; e.speed = 42.0f;
                e.attackRange = 42.0f; e.aggroRange = 145.0f; e.xp = 24;
                e.isBoss = true; e.bossName = "Capt. Vael, Hollowed Vanguard"; break;
            case EnemyKind::BossWyrm:
                e.hp = e.maxHp = 95; e.atk = 6; e.def = 1; e.speed = 38.0f;
                e.attackRange = 145.0f; e.aggroRange = 155.0f; e.xp = 32;
                e.isBoss = true; e.bossName = "Vesper Crystal Wyrm"; break;
            case EnemyKind::BossWarden:
                e.hp = e.maxHp = 145; e.atk = 8; e.def = 2; e.speed = 44.0f;
                e.attackRange = 54.0f; e.aggroRange = 175.0f; e.xp = 55;
                e.isBoss = true; e.bossName = "The Royal Warden"; break;
        }
        if (swift) e.speed *= 1.30f;
        if (armored) e.def += 2;
        return e;
    }

    // Outdoor encounters introduce each enemy job individually before combining them!
    void populateFrontier(bool millRestored, bool ridgeBossDone) {
        enemies.clear();
        drops.clear();
        clearTransient();

        // 1. East road before bridge: solo Shield Guard (teaches flank after committed swing)
        enemies.push_back(makeEnemy(EnemyKind::ShieldGuard, {1085.0f, 895.0f}, 1));

        // 2. River south path & mill: Rift Stalkers (force movement & clear jammed wheel)
        if (!millRestored) {
            enemies.push_back(makeEnemy(EnemyKind::RiftStalker, {1185.0f, 1130.0f}, 1));
            enemies.push_back(makeEnemy(EnemyKind::RiftStalker, {1395.0f, 1380.0f}, 1));
        }

        // 3. Greyneedle Ridge ascent: solo Rift Archer (teaches cover/rush), plus Boss Colossus!
        enemies.push_back(makeEnemy(EnemyKind::RiftArcher, {1560.0f, 520.0f}, 1));
        enemies.push_back(makeEnemy(EnemyKind::RiftArcher, {1650.0f, 440.0f}, 2));
        if (!ridgeBossDone) {
            enemies.push_back(makeEnemy(EnemyKind::BossColossus, {1845.0f, 305.0f}, 2));
        }

        // 4. Eastern road beyond bridge toward Hollow Gate: combined tactical patrol
        enemies.push_back(makeEnemy(EnemyKind::ShieldGuard, {1810.0f, 920.0f}, 2));
        enemies.push_back(makeEnemy(EnemyKind::RiftArcher,  {1910.0f, 905.0f}, 2));
        enemies.push_back(makeEnemy(EnemyKind::RiftStalker, {2185.0f, 900.0f}, 2));
        enemies.push_back(makeEnemy(EnemyKind::AshCultist,  {2250.0f, 880.0f}, 2));
    }

    void populateDungeon(int floor, bool surveyActive, int surveyMod) {
        enemies.clear();
        drops.clear();
        clearTransient();
        dungeonBossKilled = false;

        bool swift = surveyActive && surveyMod == 1;
        bool armored = surveyActive && surveyMod == 2;

        if (floor == 1) {
            // Room 1: solo Shield Guard, Room 2: Guard + Archer behind pillars, Room 3: Capt. Vael + Stalker
            enemies.push_back(makeEnemy(EnemyKind::ShieldGuard, {165.0f, 240.0f}, 1, swift, armored));
            enemies.push_back(makeEnemy(EnemyKind::ShieldGuard, {320.0f, 210.0f}, 1, swift, armored));
            enemies.push_back(makeEnemy(EnemyKind::RiftArcher,  {375.0f, 285.0f}, 1, swift, armored));
            enemies.push_back(makeEnemy(EnemyKind::RiftStalker, {490.0f, 220.0f}, 1, swift, armored));
            enemies.push_back(makeEnemy(EnemyKind::BossCaptain, {545.0f, 240.0f}, 2, swift, armored));
        } else if (floor == 2) {
            enemies.push_back(makeEnemy(EnemyKind::RiftStalker, {125.0f, 250.0f}, 2, swift, armored));
            enemies.push_back(makeEnemy(EnemyKind::ShieldGuard, {255.0f, 290.0f}, 2, swift, armored));
            enemies.push_back(makeEnemy(EnemyKind::RiftArcher,  {295.0f, 220.0f}, 2, swift, armored));
            enemies.push_back(makeEnemy(EnemyKind::AshCultist,  {465.0f, 240.0f}, 2, swift, armored));
            enemies.push_back(makeEnemy(EnemyKind::BossWyrm,    {575.0f, 250.0f}, 3, swift, armored));
        } else {
            // Floor 3: The Sealed Chamber + Warden + 2 Crystal Conduits
            Enemy c1 = makeEnemy(EnemyKind::AshCultist, {330.0f, 110.0f}, 3, swift, armored);
            c1.isConduit = true; c1.speed = 0.0f; c1.hp = c1.maxHp = 24;
            Enemy c2 = makeEnemy(EnemyKind::AshCultist, {330.0f, 390.0f}, 3, swift, armored);
            c2.isConduit = true; c2.speed = 0.0f; c2.hp = c2.maxHp = 24;
            enemies.push_back(c1);
            enemies.push_back(c2);
            enemies.push_back(makeEnemy(EnemyKind::ShieldGuard, {260.0f, 250.0f}, 3, swift, armored));
            enemies.push_back(makeEnemy(EnemyKind::BossWarden,  {480.0f, 250.0f}, 4, swift, armored));
        }
    }

    int findEnemyAt(Vector2 worldPos, float maxDist = 20.0f) const {
        int best = -1;
        float bestD = maxDist * maxDist;
        for (int i = 0; i < int(enemies.size()); ++i) {
            float r = enemies[i].isBoss ? 26.0f : 16.0f;
            Vector2 hitCenter{enemies[i].pos.x, enemies[i].pos.y - 12.0f};
            float d2 = distSq(worldPos, hitCenter);
            if (d2 <= r * r && d2 < bestD) {
                bestD = d2;
                best = i;
            }
        }
        return best;
    }

    void dropLootFromEnemy(const Enemy& e, BuildSystem& build, bool doubleDrops) {
        int mult = doubleDrops ? 2 : 1;
        LootDrop coins;
        coins.kind = LootDrop::Kind::Coins;
        coins.pos = {e.pos.x - 6.0f, e.pos.y + 4.0f};
        coins.amount = (e.isBoss ? 18 : 3 + build.roll(0, 3)) * mult;
        drops.push_back(coins);

        if (e.isBoss || build.roll(1, 100) <= 45) {
            LootDrop mat;
            mat.kind = LootDrop::Kind::Material;
            mat.pos = {e.pos.x + 8.0f, e.pos.y + 2.0f};
            mat.amount = (e.isBoss ? 3 : 1) * mult;
            drops.push_back(mat);
        }
        if (e.isBoss || build.roll(1, 100) <= 35) {
            LootDrop orb;
            orb.kind = LootDrop::Kind::Orb;
            orb.pos = {e.pos.x - 2.0f, e.pos.y - 6.0f};
            orb.subIndex = build.roll(0, 5);
            orb.amount = 1;
            drops.push_back(orb);
        }
        if (e.isBoss || build.roll(1, 100) <= 45) {
            LootDrop gear;
            gear.kind = LootDrop::Kind::GearItem;
            gear.pos = {e.pos.x + 4.0f, e.pos.y - 8.0f};
            int rarity = e.isBoss ? (build.roll(1, 100) <= 45 ? 3 : 2) : (build.roll(1, 100) <= 28 ? 2 : (build.roll(1, 100) <= 60 ? 1 : 0));
            gear.gear = build.generate(rarity);
            drops.push_back(std::move(gear));
        }
        if (e.kind == EnemyKind::RiftStalker || e.isBoss) {
            if (e.isBoss || build.roll(1, 100) <= 50) {
                LootDrop seal;
                seal.kind = LootDrop::Kind::Seal;
                seal.pos = {e.pos.x - 10.0f, e.pos.y - 3.0f};
                seal.amount = 1;
                drops.push_back(seal);
            }
        }
    }

    void damageEnemy(int idx, int rawDmg, Vector2 fromPos, bool isFire, bool isCold, bool isCrit,
                     PlayerStats& stats, BuildSystem& build, SynthAudio& audio, GameCamera& cam, bool doubleDrops) {
        if (idx < 0 || idx >= int(enemies.size())) return;
        Enemy& e = enemies[idx];

        // Shield Guard blocks 50% damage from front unless in Recovery!
        float mod = 1.0f;
        if (e.kind == EnemyKind::ShieldGuard) {
            Vector2 toAtk = vecNorm({fromPos.x - e.pos.x, fromPos.y - e.pos.y});
            float dot = toAtk.x * e.facing.x + toAtk.y * e.facing.y;
            if (e.ai == EnemyAiState::Recover) {
                mod = 1.5f; // Flank / recovery punish!
            } else if (dot > 0.35f) {
                mod = 0.5f;
            }
        }
        // Warden protected while conduits alive!
        if (e.kind == EnemyKind::BossWarden) {
            int conduits = 0;
            for (const auto& other : enemies) if (other.isConduit && other.hp > 0) ++conduits;
            if (conduits > 0) mod = 0.35f;
        }

        int finalDmg = std::max(1, int(std::round(rawDmg * mod)) - e.def);
        if (isCrit) finalDmg = (finalDmg * 3) / 2;

        e.hp -= finalDmg;
        e.hurtFlash = 0.14f;
        if (isFire) e.igniteTimer = 2.4f;
        if (isCold) e.chillTimer = 2.6f;

        Color txtCol = isCrit ? pal::amber : (mod > 1.2f ? pal::jade : (mod < 0.6f ? pal::stoneHi : pal::bone));
        addFloatText(e.pos, mod < 0.6f ? TextFormat("%d (BLK)", finalDmg) : TextFormat("%d", finalDmg), txtCol);
        spawnParticles({e.pos.x, e.pos.y - 10.0f}, isFire ? pal::amberGlow : isCold ? pal::frost : pal::crimson, isCrit ? 12 : 6);

        if (isCrit || e.hp <= 0) {
            hitStop = std::max(hitStop, 0.045f);
            cam.addTrauma(0.35f);
            audio.play(Cue::Crit);
        } else {
            hitStop = std::max(hitStop, 0.018f);
            audio.play(Cue::Hit);
        }

        if (e.hp <= 0) {
            if (e.isBoss && !e.isRidgeBoss) dungeonBossKilled = true;
            stats.gainXp(e.xp);
            dropLootFromEnemy(e, build, doubleDrops);
            if (targetEnemyIdx == idx) targetEnemyIdx = -1;
            else if (targetEnemyIdx > idx) --targetEnemyIdx;
            enemies.erase(enemies.begin() + idx);
        }
    }

    void triggerPlayerAttack(Hero& hero, const CastProfile& cast, Vector2 targetWorld,
                             PlayerStats& stats, BuildSystem& build, SynthAudio& audio, GameCamera& cam, bool doubleDrops) {
        Vector2 dir = vecNorm({targetWorld.x - hero.pos.x, targetWorld.y - hero.pos.y});
        if (Vector2LengthSqr(dir) < 0.01f) dir = hero.aimDir;

        if (cast.skill == 0) {
            // Cleave
            hero.startMelee(dir, cast.speedMul, cast.areaBurst ? 1.45f : 1.0f, cast.fire);
            audio.play(Cue::Slash);
        } else if (cast.skill == 1) {
            // Fireball
            hero.startCast(dir, false, true);
            audio.play(Cue::FireCast);
        } else {
            // Frost Nova
            hero.startCast(dir, true, cast.fire);
            audio.play(Cue::FrostCast);
        }
        attackCooldown = cast.interval;
        (void)stats; (void)build; (void)cam; (void)doubleDrops;
    }

    void executePlayerHitFrame(const Hero& hero, const CastProfile& cast, bool meleeNow, bool castNow,
                               PlayerStats& stats, BuildSystem& build, SynthAudio& audio, GameCamera& cam, bool doubleDrops) {
        if (meleeNow) {
            Vector2 dir = hero.aimDir;
            for (int i = int(enemies.size()) - 1; i >= 0; --i) {
                Vector2 toE{enemies[i].pos.x - hero.pos.x, enemies[i].pos.y - hero.pos.y};
                float d = std::sqrt(toE.x * toE.x + toE.y * toE.y);
                if (d > cast.radius + (enemies[i].isBoss ? 14.0f : 6.0f)) continue;
                Vector2 n = vecNorm(toE);
                float dot = n.x * dir.x + n.y * dir.y;
                if (d < 14.0f || dot >= 0.15f) {
                    bool crit = (build.roll(1, 100) <= 18);
                    damageEnemy(i, cast.damage, hero.pos, cast.fire, false, crit, stats, build, audio, cam, doubleDrops);
                }
            }
        }
        if (castNow) {
            if (cast.skill == 1) {
                // Fireball (1 or 3 projectiles with Multi-Projectile!)
                float baseAng = std::atan2(hero.aimDir.y, hero.aimDir.x);
                int nProj = cast.count;
                for (int p = 0; p < nProj; ++p) {
                    float spread = (nProj == 1) ? 0.0f : (float(p) - 1.0f) * 0.24f;
                    float ang = baseAng + spread;
                    Projectile pr;
                    pr.fromPlayer = true;
                    pr.fire = true;
                    pr.pos = {hero.pos.x + std::cos(ang) * 10.0f, hero.pos.y - 12.0f + std::sin(ang) * 10.0f};
                    pr.vel = {std::cos(ang) * 185.0f, std::sin(ang) * 185.0f};
                    pr.blastRadius = cast.areaBurst ? 34.0f : 22.0f;
                    pr.damage = cast.damage;
                    projectiles.push_back(pr);
                }
            } else {
                // Frost Nova radial burst around hero
                hazards.push_back({true, cast.fire, true, hero.pos, cast.radius, 0.35f, 0.35f, cast.damage, true});
                spawnParticles({hero.pos.x, hero.pos.y - 8.0f}, pal::frost, 18, 85.0f);
                for (int i = int(enemies.size()) - 1; i >= 0; --i) {
                    if (dist(enemies[i].pos, hero.pos) <= cast.radius + 10.0f) {
                        bool crit = (build.roll(1, 100) <= 15);
                        damageEnemy(i, cast.damage, hero.pos, cast.fire, true, crit, stats, build, audio, cam, doubleDrops);
                    }
                }
            }
        }
    }

    template <typename WorldLike>
    void update(float dt, Hero& hero, const WorldLike& map, PlayerStats& stats, BuildSystem& build,
                SynthAudio& audio, GameCamera& cam, bool doubleDrops, bool& outPlayerFell) {
        outPlayerFell = false;
        if (hitStop > 0.0f) {
            hitStop = std::max(0.0f, hitStop - dt);
            return;
        }
        attackCooldown = std::max(0.0f, attackCooldown - dt);

        // Update particles & floating combat text
        for (int i = int(particles.size()) - 1; i >= 0; --i) {
            particles[i].life -= dt;
            particles[i].pos.x += particles[i].vel.x * dt;
            particles[i].pos.y += particles[i].vel.y * dt;
            if (particles[i].life <= 0.0f) particles.erase(particles.begin() + i);
        }
        for (int i = int(texts.size()) - 1; i >= 0; --i) {
            texts[i].life -= dt;
            texts[i].pos.y -= 18.0f * dt;
            if (texts[i].life <= 0.0f) texts.erase(texts.begin() + i);
        }

        // Update projectiles
        for (int i = int(projectiles.size()) - 1; i >= 0; --i) {
            auto& pr = projectiles[i];
            pr.life -= dt;
            pr.pos.x += pr.vel.x * dt;
            pr.pos.y += pr.vel.y * dt;

            if (pr.life <= 0.0f || map.circleBlocked({pr.pos.x, pr.pos.y + 6.0f}, 3.0f)) {
                if (pr.fromPlayer && pr.fire) {
                    hazards.push_back({true, true, false, {pr.pos.x, pr.pos.y + 6.0f}, pr.blastRadius, 0.25f, 0.25f, pr.damage, true});
                    spawnParticles(pr.pos, pal::amberGlow, 10, 55.0f);
                }
                projectiles.erase(projectiles.begin() + i);
                continue;
            }

            if (pr.fromPlayer) {
                int hitIdx = -1;
                for (int ei = 0; ei < int(enemies.size()); ++ei) {
                    float hr = enemies[ei].isBoss ? 20.0f : 12.0f;
                    if (nearPt(pr.pos, {enemies[ei].pos.x, enemies[ei].pos.y - 10.0f}, hr + pr.radius)) {
                        hitIdx = ei;
                        break;
                    }
                }
                if (hitIdx >= 0) {
                    Vector2 blastCenter = enemies[hitIdx].pos;
                    hazards.push_back({true, true, false, blastCenter, pr.blastRadius, 0.25f, 0.25f, pr.damage, true});
                    spawnParticles({blastCenter.x, blastCenter.y - 10.0f}, pal::amberGlow, 14, 70.0f);
                    for (int ei = int(enemies.size()) - 1; ei >= 0; --ei) {
                        if (dist(enemies[ei].pos, blastCenter) <= pr.blastRadius) {
                            bool crit = (build.roll(1, 100) <= 18);
                            damageEnemy(ei, pr.damage, hero.pos, true, false, crit, stats, build, audio, cam, doubleDrops);
                        }
                    }
                    projectiles.erase(projectiles.begin() + i);
                }
            } else {
                // Enemy projectile vs hero (check dodge i-frames!)
                if (nearPt(pr.pos, {hero.pos.x, hero.pos.y - 10.0f}, 9.0f + pr.radius)) {
                    if (hero.iframeTimer > 0.0f) {
                        if (!hero.evadedRecently) {
                            hero.evadedRecently = true;
                            hero.dodgeCooldown = std::min(hero.dodgeCooldown, 0.2f);
                            addFloatText(hero.pos, "EVADED", pal::jade);
                            audio.play(Cue::Dodge);
                        }
                    } else {
                        int dmg = std::max(1, pr.damage - stats.def);
                        stats.hp -= dmg;
                        hero.startHurt();
                        cam.addTrauma(0.32f);
                        audio.play(Cue::Hit);
                        addFloatText(hero.pos, TextFormat("-%d", dmg), pal::crimson);
                        if (stats.hp <= 0) {
                            stats.hp = 0;
                            hero.startFall();
                            outPlayerFell = true;
                        }
                    }
                    projectiles.erase(projectiles.begin() + i);
                }
            }
        }

        // Update ground hazards (visual rings + enemy mortar circles / rift mires)
        for (int i = int(hazards.size()) - 1; i >= 0; --i) {
            auto& hz = hazards[i];
            hz.timer -= dt;
            if (!hz.isPlayerNova && !hz.triggered && hz.timer <= 0.12f) {
                hz.triggered = true;
                spawnParticles(hz.pos, hz.isFrost ? pal::frost : pal::amberGlow, 14, 65.0f);
                if (nearPt(hero.pos, hz.pos, hz.radius)) {
                    if (hero.iframeTimer > 0.0f) {
                        if (!hero.evadedRecently) {
                            hero.evadedRecently = true;
                            addFloatText(hero.pos, "EVADED", pal::jade);
                        }
                    } else {
                        int dmg = std::max(1, hz.damage - stats.def);
                        stats.hp -= dmg;
                        hero.startHurt();
                        cam.addTrauma(0.4f);
                        audio.play(Cue::Hit);
                        addFloatText(hero.pos, TextFormat("-%d", dmg), pal::crimson);
                        if (stats.hp <= 0) {
                            stats.hp = 0;
                            hero.startFall();
                            outPlayerFell = true;
                        }
                    }
                }
            }
            if (hz.timer <= 0.0f) hazards.erase(hazards.begin() + i);
        }

        // Update enemies & bosses
        for (int i = int(enemies.size()) - 1; i >= 0; --i) {
            Enemy& e = enemies[i];
            e.hurtFlash = std::max(0.0f, e.hurtFlash - dt);
            e.cooldown = std::max(0.0f, e.cooldown - dt);
            e.chillTimer = std::max(0.0f, e.chillTimer - dt);
            if (e.igniteTimer > 0.0f) {
                float prev = e.igniteTimer;
                e.igniteTimer = std::max(0.0f, e.igniteTimer - dt);
                if (int(prev * 2.0f) != int(e.igniteTimer * 2.0f)) {
                    e.hp -= 1;
                    addFloatText(e.pos, "1", pal::amberGlow);
                    if (e.hp <= 0) {
                        if (e.isBoss && !e.isRidgeBoss) dungeonBossKilled = true;
                        stats.gainXp(e.xp);
                        dropLootFromEnemy(e, build, doubleDrops);
                        enemies.erase(enemies.begin() + i);
                        continue;
                    }
                }
            }

            if (e.isConduit) continue;

            float d = dist(e.pos, hero.pos);
            float effSpd = e.speed * (e.chillTimer > 0.0f ? 0.55f : 1.0f);

            if (e.ai == EnemyAiState::Idle) {
                if (d <= e.aggroRange) e.ai = EnemyAiState::Chase;
            } else if (e.ai == EnemyAiState::Chase) {
                Vector2 dir = vecNorm({hero.pos.x - e.pos.x, hero.pos.y - e.pos.y});
                if (Vector2LengthSqr(dir) > 0.001f) e.facing = dir;

                if (e.kind == EnemyKind::RiftArcher) {
                    bool los = true;
                    // Line of sight blocked by obstacles/pillars
                    for (int s = 1; s <= 10; ++s) {
                        float u = float(s) / 11.0f;
                        if (map.circleBlocked({e.pos.x + (hero.pos.x - e.pos.x) * u, e.pos.y + (hero.pos.y - e.pos.y) * u}, 2.5f)) {
                            los = false;
                            break;
                        }
                    }
                    if (d <= e.attackRange && los && e.cooldown <= 0.0f) {
                        e.ai = EnemyAiState::Windup;
                        e.stateTimer = 0.65f;
                        e.teleTarget = hero.pos;
                        e.hitFired = false;
                    } else if (d > e.attackRange * 0.75f || !los) {
                        e.pos = map.moveWithSlide(e.pos, Vector2Scale(dir, effSpd * dt), 6.0f);
                    }
                } else {
                    if (d <= e.attackRange && e.cooldown <= 0.0f) {
                        e.ai = EnemyAiState::Windup;
                        e.stateTimer = (e.kind == EnemyKind::ShieldGuard) ? 0.55f
                                     : (e.kind == EnemyKind::BossWarden || e.kind == EnemyKind::BossColossus) ? 0.72f
                                     : 0.48f;
                        e.teleTarget = hero.pos;
                        e.hitFired = false;
                    } else {
                        e.pos = map.moveWithSlide(e.pos, Vector2Scale(dir, effSpd * dt), e.isBoss ? 10.0f : 6.0f);
                    }
                }
            } else if (e.ai == EnemyAiState::Windup) {
                e.stateTimer -= dt;
                if (e.stateTimer <= 0.0f && !e.hitFired) {
                    e.hitFired = true;
                    if (e.kind == EnemyKind::RiftArcher) {
                        Vector2 dir = vecNorm({e.teleTarget.x - e.pos.x, e.teleTarget.y - e.pos.y});
                        Projectile pr;
                        pr.fromPlayer = false;
                        pr.pos = {e.pos.x + dir.x * 8.0f, e.pos.y - 10.0f + dir.y * 8.0f};
                        pr.vel = Vector2Scale(dir, 175.0f);
                        pr.damage = e.atk;
                        pr.radius = 4.0f;
                        projectiles.push_back(pr);
                    } else if (e.kind == EnemyKind::AshCultist || e.kind == EnemyKind::BossWyrm) {
                        hazards.push_back({false, e.kind == EnemyKind::AshCultist, e.kind == EnemyKind::BossWyrm,
                                           e.teleTarget, e.isBoss ? 36.0f : 24.0f, 0.75f, 0.75f, e.atk, false});
                        if (e.kind == EnemyKind::BossWyrm) {
                            float baseA = std::atan2(e.teleTarget.y - e.pos.y, e.teleTarget.x - e.pos.x);
                            for (int b = -1; b <= 1; ++b) {
                                float ang = baseA + b * 0.35f;
                                Projectile pr{false, false, true, {e.pos.x, e.pos.y - 12.0f}, {std::cos(ang) * 135.0f, std::sin(ang) * 135.0f}, 5.0f, 16.0f, 1.5f, e.atk};
                                projectiles.push_back(pr);
                            }
                        }
                    } else {
                        // Melee / Boss slam / Stalker pounce
                        if (e.kind == EnemyKind::RiftStalker) {
                            Vector2 dash = vecNorm({e.teleTarget.x - e.pos.x, e.teleTarget.y - e.pos.y});
                            e.pos = map.moveWithSlide(e.pos, Vector2Scale(dash, 22.0f), 6.0f);
                            hazards.push_back({false, false, false, e.pos, 20.0f, 1.1f, 1.1f, std::max(2, e.atk / 2), false});
                        }
                        float hitR = e.isBoss ? 48.0f : 32.0f;
                        Vector2 hitCenter = (e.kind == EnemyKind::BossColossus || e.kind == EnemyKind::BossWarden)
                            ? e.pos : e.teleTarget;
                        if (nearPt(hero.pos, hitCenter, hitR)) {
                            if (hero.iframeTimer > 0.0f) {
                                if (!hero.evadedRecently) {
                                    hero.evadedRecently = true;
                                    hero.dodgeCooldown = std::min(hero.dodgeCooldown, 0.2f);
                                    addFloatText(hero.pos, "EVADED", pal::jade);
                                    audio.play(Cue::Dodge);
                                }
                            } else {
                                int dmg = std::max(1, e.atk - stats.def);
                                stats.hp -= dmg;
                                hero.startHurt();
                                cam.addTrauma(e.isBoss ? 0.55f : 0.3f);
                                audio.play(Cue::Hit);
                                addFloatText(hero.pos, TextFormat("-%d", dmg), pal::crimson);
                                if (stats.hp <= 0) {
                                    stats.hp = 0;
                                    hero.startFall();
                                    outPlayerFell = true;
                                }
                            }
                        }
                        if (e.kind == EnemyKind::BossWarden) {
                            // Warden phase 2 crystal ring below 60% HP
                            if (e.hp * 10 <= e.maxHp * 6) {
                                for (int k = 0; k < 6; ++k) {
                                    float ang = float(k) * (PI / 3.0f) + 0.2f;
                                    projectiles.push_back({false, false, true, {e.pos.x, e.pos.y - 12.0f}, {std::cos(ang) * 115.0f, std::sin(ang) * 115.0f}, 5.0f, 14.0f, 1.7f, e.atk - 1});
                                }
                            }
                        }
                    }
                    e.ai = EnemyAiState::Recover;
                    e.stateTimer = (e.kind == EnemyKind::ShieldGuard) ? 0.80f : (e.isBoss ? 0.90f : 0.45f);
                    e.cooldown = e.isBoss ? 1.15f : 0.95f;
                }
            } else if (e.ai == EnemyAiState::Recover) {
                e.stateTimer -= dt;
                if (e.stateTimer <= 0.0f) e.ai = EnemyAiState::Chase;
            }
        }
    }

    // Auto-collect walkover loot drops; returns notification string if any
    std::string collectDrops(Vector2 heroPos, PlayerStats& stats, BuildSystem& build, SynthAudio& audio) {
        std::string msg;
        for (int i = int(drops.size()) - 1; i >= 0; --i) {
            if (!nearPt(heroPos, drops[i].pos, 18.0f)) continue;
            auto& d = drops[i];
            if (d.kind == LootDrop::Kind::Coins) {
                stats.coins += d.amount;
                msg = TextFormat("+%d coins", d.amount);
            } else if (d.kind == LootDrop::Kind::Material) {
                stats.materials += d.amount;
                msg = TextFormat("+%d materials", d.amount);
            } else if (d.kind == LootDrop::Kind::Herb) {
                stats.herbs += d.amount;
                msg = "Gathered Silverleaf Herb";
            } else if (d.kind == LootDrop::Kind::Seal) {
                stats.seals += d.amount;
                msg = "+1 Shade Seal";
            } else if (d.kind == LootDrop::Kind::Orb) {
                ++build.orbs[d.subIndex];
                msg = std::string("Found Orb of ") + ORB_NAMES[d.subIndex];
            } else if (d.kind == LootDrop::Kind::Gem) {
                ++build.looseGems[d.subIndex];
                msg = std::string("Found ") + GEM_NAMES[d.subIndex] + " Support Gem";
            } else if (d.kind == LootDrop::Kind::GearItem) {
                if (!build.take(d.gear)) {
                    msg = "Pack full! Salvage or drop an item (I).";
                    continue;
                }
                msg = std::string("Looted ") + RARITY_NAMES[d.gear.rarity] + " " + BuildSystem::baseName(d.gear);
            }
            audio.play(Cue::Loot);
            drops.erase(drops.begin() + i);
        }
        return msg;
    }

    void drawDropsAndTelegraphs(float time, Vector2 mouseWorld) const {
        // Enemy telegraphs
        for (const auto& e : enemies) {
            if (e.ai == EnemyAiState::Windup) {
                if (e.kind == EnemyKind::RiftArcher) {
                    DrawLineEx({e.pos.x, e.pos.y - 10.0f}, {e.teleTarget.x, e.teleTarget.y - 6.0f}, 1.5f, Fade(pal::violet, 0.75f));
                } else {
                    float r = e.isBoss ? 48.0f : 32.0f;
                    Vector2 c = (e.kind == EnemyKind::BossColossus || e.kind == EnemyKind::BossWarden) ? e.pos : e.teleTarget;
                    DrawCircleV(c, r, Fade(pal::crimson, 0.18f));
                    DrawCircleLines(int(c.x), int(c.y), r, Fade(pal::crimson, 0.78f));
                }
            }
            if (e.ai == EnemyAiState::Recover && e.kind == EnemyKind::ShieldGuard) {
                DrawText("FLANK!", int(e.pos.x) - 14, int(e.pos.y) - 42, 8, pal::jade);
            }
        }

        // Ground hazards (mortar warning circles & nova rings)
        for (const auto& hz : hazards) {
            if (hz.isPlayerNova) {
                float u = 1.0f - hz.timer / hz.maxTime;
                DrawCircleLines(int(hz.pos.x), int(hz.pos.y), hz.radius * (0.4f + 0.6f * u),
                                Fade(hz.isFrost ? pal::frost : pal::amberGlow, 1.0f - u));
            } else {
                DrawCircleV(hz.pos, hz.radius, Fade(hz.isFrost ? pal::frost : pal::crimson, 0.22f));
                DrawCircleLines(int(hz.pos.x), int(hz.pos.y), hz.radius, pal::amberGlow);
            }
        }

        // Glowing loot drops (Image 4 style!)
        for (const auto& d : drops) {
            float bob = std::sin(time * 4.2f + d.pos.x) * 2.0f;
            int x = int(std::round(d.pos.x)), y = int(std::round(d.pos.y + bob));
            Color col = pal::gold;
            if (d.kind == LootDrop::Kind::Orb) col = pal::jade;
            if (d.kind == LootDrop::Kind::Gem) col = pal::violet;
            if (d.kind == LootDrop::Kind::GearItem) col = RARITY_COLORS[d.gear.rarity];

            DrawEllipse(x, int(d.pos.y) + 2, 5, 2, {14, 12, 20, 110});
            BeginBlendMode(BLEND_ADDITIVE);
            DrawCircleGradient({float(x), float(y - 4)}, 11.0f, Fade(col, 0.45f), Fade(col, 0.0f));
            EndBlendMode();
            DrawRectangle(x - 3, y - 7, 6, 6, pal::outline);
            DrawRectangle(x - 2, y - 6, 4, 4, col);
            DrawPixel(x - 1, y - 5, pal::bone);

            if (nearPt(mouseWorld, d.pos, 18.0f)) {
                const char* lbl = (d.kind == LootDrop::Kind::Coins) ? TextFormat("%d Coins", d.amount)
                                : (d.kind == LootDrop::Kind::Material) ? TextFormat("%d Materials", d.amount)
                                : (d.kind == LootDrop::Kind::Orb) ? TextFormat("Orb: %s", ORB_NAMES[d.subIndex])
                                : (d.kind == LootDrop::Kind::Gem) ? TextFormat("Gem: %s", GEM_NAMES[d.subIndex])
                                : (d.kind == LootDrop::Kind::GearItem) ? BuildSystem::baseName(d.gear)
                                : "Shade Seal";
                int tw = MeasureText(lbl, 10);
                DrawRectangle(x - tw / 2 - 4, y - 22, tw + 8, 13, pal::uiInk);
                DrawRectangleLines(x - tw / 2 - 4, y - 22, tw + 8, 13, col);
                DrawText(lbl, x - tw / 2, y - 20, 10, col);
            }
        }
    }

    void drawProjectilesAndFx(const MonsterAtlas& monsters, float time) const {
        (void)time;
        for (const auto& pr : projectiles) {
            Color c = pr.fromPlayer ? (pr.fire ? pal::amberGlow : pal::frost) : (pr.frost ? pal::frost : pal::violet);
            BeginBlendMode(BLEND_ADDITIVE);
            DrawCircleGradient(pr.pos, pr.radius * 2.2f, Fade(c, 0.65f), Fade(c, 0.0f));
            EndBlendMode();
            DrawCircleV(pr.pos, pr.radius, c);
            DrawCircleV(pr.pos, pr.radius * 0.45f, pal::bone);
        }
        for (const auto& pt : particles) {
            uint8_t a = uint8_t(255.0f * std::clamp(pt.life / pt.maxLife, 0.0f, 1.0f));
            DrawRectangle(int(pt.pos.x), int(pt.pos.y), int(pt.size), int(pt.size), {pt.color.r, pt.color.g, pt.color.b, a});
        }
        for (const auto& ft : texts) {
            uint8_t a = uint8_t(255.0f * std::clamp(ft.life / 0.75f, 0.0f, 1.0f));
            DrawText(ft.text.c_str(), int(ft.pos.x) - 6, int(ft.pos.y), 10, {ft.color.r, ft.color.g, ft.color.b, a});
        }
        (void)monsters;
    }

    void drawEnemyHealthBars() const {
        for (const auto& e : enemies) {
            if (e.isBoss || e.hp >= e.maxHp) continue;
            int bx = int(e.pos.x) - 10;
            int by = int(e.pos.y) - 34;
            DrawRectangle(bx - 1, by - 1, 22, 4, pal::outline);
            DrawRectangle(bx, by, 20 * std::max(0, e.hp) / std::max(1, e.maxHp), 2, pal::crimson);
        }
    }
};

} // namespace hg
