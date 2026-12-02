#pragma once
// Hero entity: movement, 8 directional animations, dynamic sash physics,
// dodge roll with invulnerability frames, melee contact frame, and spell windup.

#include "art/HeroArt.hpp"
#include "core/Types.hpp"

namespace hg {

struct Hero {
    static constexpr float WALK_SPEED = 72.0f;
    static constexpr float FOOT_RADIUS = 4.0f;
    static constexpr float IDLE_FRAME_DT = 0.18f;
    static constexpr float WALK_PX_PER_FRAME = 5.0f;

    Vector2 pos{0.0f, 0.0f};
    Vector2 vel{0.0f, 0.0f};
    Dir facing = Dir::S;
    Vector2 aimDir{0.0f, 1.0f};

    HeroAnim anim = HeroAnim::Idle;
    float animTimer = 0.0f;
    int animFrame = 0;
    float idleTimer = 0.0f;
    int idleFrame = 0;
    float walkDist = 0.0f;
    int walkFrame = 0;
    int prevWalkStep = -1;
    bool stepPulse = false;

    // Combat & action state
    bool meleeHitPending = false;
    bool castFirePending = false;
    float dodgeCooldown = 0.0f;
    float iframeTimer = 0.0f;
    float hurtFlash = 0.0f;
    Vector2 dodgeDir{0.0f, 1.0f};
    bool evadedRecently = false;
    float skillSwingWidth = 1.0f; // widens when Area Burst linked
    bool skillFiery = false;
    bool skillFrost = false;

    // 3-segment sash chain (4 nodes in world coordinates)
    std::array<Vector2, 4> sashNodes{};
    bool sashInit = false;
    float swayClock = 0.0f;

    static Dir dirFromVec(Vector2 d, Dir fallback) {
        if (Vector2LengthSqr(d) < 0.01f) return fallback;
        if (std::abs(d.x) > std::abs(d.y)) return (d.x > 0.0f) ? Dir::E : Dir::W;
        return (d.y > 0.0f) ? Dir::S : Dir::N;
    }

    Vector2 sashAnchor() const {
        float bx = std::round(pos.x);
        float by = std::round(pos.y);
        float bob = (anim == HeroAnim::Idle && (idleFrame == 1 || idleFrame == 2)) ? -1.0f : 0.0f;
        if (anim == HeroAnim::Interact) bob += 3.0f;
        switch (facing) {
            case Dir::S: return {bx + 2.0f, by - 13.0f + bob};
            case Dir::N: return {bx - 2.0f, by - 13.0f + bob};
            case Dir::E: return {bx - 1.0f, by - 13.0f + bob};
            case Dir::W: return {bx + 1.0f, by - 13.0f + bob};
        }
        return {bx + 2.0f, by - 13.0f};
    }

    void resetSash() {
        Vector2 a = sashAnchor();
        for (int i = 0; i < 4; ++i) {
            sashNodes[i] = {a.x + (facing == Dir::S ? 0.4f * i : 0.0f), a.y + 3.0f * i};
        }
        sashInit = true;
    }

    void updateFacing(Vector2 moveDir) {
        float ax = std::abs(moveDir.x);
        float ay = std::abs(moveDir.y);
        if (ax < 0.01f && ay < 0.01f) return;

        bool currentlyHoriz = (facing == Dir::E || facing == Dir::W);
        if (currentlyHoriz) {
            if (ay > ax * 1.15f) facing = (moveDir.y > 0.0f) ? Dir::S : Dir::N;
            else if (ax > 0.01f) facing = (moveDir.x > 0.0f) ? Dir::E : Dir::W;
        } else {
            if (ax > ay * 1.15f) facing = (moveDir.x > 0.0f) ? Dir::E : Dir::W;
            else if (ay > 0.01f) facing = (moveDir.y > 0.0f) ? Dir::S : Dir::N;
        }
    }

    bool actionLocked() const {
        return anim == HeroAnim::Melee || anim == HeroAnim::Cast ||
               anim == HeroAnim::Dodge || anim == HeroAnim::Hurt ||
               anim == HeroAnim::Interact || anim == HeroAnim::Fall;
    }

    void startMelee(Vector2 targetDir, float speedMul = 1.0f, float widthMul = 1.0f, bool fiery = false) {
        aimDir = Vector2LengthSqr(targetDir) > 0.001f ? vecNorm(targetDir) : aimDir;
        facing = dirFromVec(aimDir, facing);
        anim = HeroAnim::Melee;
        animTimer = 0.0f;
        animFrame = 0;
        meleeHitPending = true;
        skillSwingWidth = widthMul;
        skillFiery = fiery;
        skillFrost = false;
        (void)speedMul;
    }

    void startCast(Vector2 targetDir, bool frost, bool fiery) {
        aimDir = Vector2LengthSqr(targetDir) > 0.001f ? vecNorm(targetDir) : aimDir;
        facing = dirFromVec(aimDir, facing);
        anim = HeroAnim::Cast;
        animTimer = 0.0f;
        animFrame = 0;
        castFirePending = true;
        skillFrost = frost;
        skillFiery = fiery;
    }

    bool startDodge(Vector2 dir) {
        if (dodgeCooldown > 0.0f || anim == HeroAnim::Fall) return false;
        dodgeDir = Vector2LengthSqr(dir) > 0.01f ? vecNorm(dir) : aimDir;
        facing = dirFromVec(dodgeDir, facing);
        anim = HeroAnim::Dodge;
        animTimer = 0.0f;
        animFrame = 0;
        dodgeCooldown = 0.65f;
        iframeTimer = 0.24f;
        evadedRecently = false;
        return true;
    }

    void startHurt() {
        if (anim == HeroAnim::Fall) return;
        anim = HeroAnim::Hurt;
        animTimer = 0.0f;
        animFrame = 0;
        hurtFlash = 0.18f;
        meleeHitPending = false;
        castFirePending = false;
    }

    void startInteract(Vector2 targetDir) {
        if (actionLocked()) return;
        if (Vector2LengthSqr(targetDir) > 0.01f) facing = dirFromVec(targetDir, facing);
        anim = HeroAnim::Interact;
        animTimer = 0.0f;
        animFrame = 0;
    }

    void startFall() {
        anim = HeroAnim::Fall;
        animTimer = 0.0f;
        animFrame = 0;
        meleeHitPending = false;
        castFirePending = false;
    }

    void revive() {
        anim = HeroAnim::Idle;
        animTimer = 0.0f;
        animFrame = 0;
        iframeTimer = 0.4f;
        hurtFlash = 0.0f;
        resetSash();
    }

    // Returns true on the exact frame a melee swing connects or cast releases
    bool tickAnimation(float dt, Vector2 actualDelta, Vector2 desiredDir, float attackSpeedScale = 1.0f,
                       bool* outMeleeHitNow = nullptr, bool* outCastNow = nullptr) {
        swayClock += dt;
        stepPulse = false;
        if (outMeleeHitNow) *outMeleeHitNow = false;
        if (outCastNow) *outCastNow = false;

        dodgeCooldown = std::max(0.0f, dodgeCooldown - dt);
        iframeTimer = std::max(0.0f, iframeTimer - dt);
        hurtFlash = std::max(0.0f, hurtFlash - dt);

        float moved = std::sqrt(actualDelta.x * actualDelta.x + actualDelta.y * actualDelta.y);
        vel = (dt > 0.0f) ? Vector2{actualDelta.x / dt, actualDelta.y / dt} : Vector2{0.0f, 0.0f};

        if (anim == HeroAnim::Fall) {
            animTimer += dt;
            animFrame = std::min(4, int(animTimer / 0.12f));
            updateSash(dt);
            return false;
        }

        if (actionLocked()) {
            float frameDt = 0.055f;
            int totalFrames = 5;
            if (anim == HeroAnim::Melee) {
                frameDt = 0.052f / std::max(0.6f, attackSpeedScale);
                totalFrames = 5;
            } else if (anim == HeroAnim::Cast) {
                frameDt = 0.056f / std::max(0.6f, attackSpeedScale);
                totalFrames = 5;
            } else if (anim == HeroAnim::Dodge) {
                frameDt = 0.056f;
                totalFrames = 5;
            } else if (anim == HeroAnim::Hurt) {
                frameDt = 0.065f;
                totalFrames = 3;
            } else if (anim == HeroAnim::Interact) {
                frameDt = 0.065f;
                totalFrames = 4;
            }

            animTimer += dt;
            animFrame = int(animTimer / frameDt);

            // Melee hits on frame 2 (exact blade swing frame)
            if (anim == HeroAnim::Melee && meleeHitPending && animFrame >= 2) {
                meleeHitPending = false;
                if (outMeleeHitNow) *outMeleeHitNow = true;
            }
            // Cast releases on frame 2
            if (anim == HeroAnim::Cast && castFirePending && animFrame >= 2) {
                castFirePending = false;
                if (outCastNow) *outCastNow = true;
            }

            if (animFrame >= totalFrames) {
                anim = HeroAnim::Idle;
                animTimer = 0.0f;
                animFrame = 0;
            }
            updateSash(dt);
            return false;
        }

        if (Vector2LengthSqr(desiredDir) > 0.01f) {
            updateFacing(desiredDir);
            aimDir = vecNorm(desiredDir);
        }

        if (moved > 0.05f) {
            anim = HeroAnim::Walk;
            walkDist += moved;
            int totalSteps = int(walkDist / WALK_PX_PER_FRAME);
            walkFrame = totalSteps % 6;
            if (totalSteps != prevWalkStep) {
                prevWalkStep = totalSteps;
                if (walkFrame == 0 || walkFrame == 3) stepPulse = true;
            }
            idleTimer = 0.0f;
            idleFrame = 0;
        } else {
            anim = HeroAnim::Idle;
            idleTimer += dt;
            while (idleTimer >= IDLE_FRAME_DT) {
                idleTimer -= IDLE_FRAME_DT;
                idleFrame = (idleFrame + 1) % 4;
            }
        }

        updateSash(dt);
        return true;
    }

    void updateSash(float dt) {
        if (!sashInit) resetSash();
        Vector2 anchor = sashAnchor();
        sashNodes[0] = anchor;

        float sideBias = (facing == Dir::S) ? 1.4f : (facing == Dir::N) ? -1.4f : (facing == Dir::E) ? -1.0f : 1.2f;
        float gaitSwing = (anim == HeroAnim::Walk) ? std::sin(float(walkFrame) * (2.0f * PI / 6.0f)) * 1.3f : 0.0f;
        float breeze = std::sin(swayClock * 2.2f) * 0.45f;

        for (int i = 1; i < 4; ++i) {
            Vector2 target{
                anchor.x + sideBias * (float(i) / 3.0f) - vel.x * 0.025f * i + (gaitSwing + breeze) * (0.35f * i),
                anchor.y + 3.1f * i - std::abs(vel.y) * 0.008f * i
            };
            float k = 1.0f - std::exp(-18.0f * dt);
            sashNodes[i].x += (target.x - sashNodes[i].x) * k;
            sashNodes[i].y += (target.y - sashNodes[i].y) * k;

            Vector2 d{sashNodes[i].x - sashNodes[i - 1].x, sashNodes[i].y - sashNodes[i - 1].y};
            float len = std::sqrt(d.x * d.x + d.y * d.y);
            if (len > 3.2f && len > 0.001f) {
                sashNodes[i].x = sashNodes[i - 1].x + d.x * (3.2f / len);
                sashNodes[i].y = sashNodes[i - 1].y + d.y * (3.2f / len);
            }
        }
    }

    Rectangle spriteRect() const {
        float bx = std::round(pos.x);
        float by = std::round(pos.y);
        return {bx - 8.0f, by - 30.0f, 16.0f, 30.0f};
    }

    void drawSash(Color tint = WHITE) const {
        if (!sashInit || anim == HeroAnim::Dodge || anim == HeroAnim::Fall) return;
        auto mix = [&](Color c) -> Color {
            return {
                uint8_t((int(c.r) * tint.r) / 255),
                uint8_t((int(c.g) * tint.g) / 255),
                uint8_t((int(c.b) * tint.b) / 255),
                uint8_t((int(c.a) * tint.a) / 255)
            };
        };

        const Color cOut = mix(pal::outline);
        const Color cMain = mix(pal::sash);
        const Color cHi = mix(pal::sashLight);

        for (int i = 0; i < 3; ++i) {
            Vector2 a = sashNodes[i];
            Vector2 b = sashNodes[i + 1];
            for (int s = 0; s <= 4; ++s) {
                float u = float(s) / 4.0f;
                int px = int(std::round(a.x + (b.x - a.x) * u));
                int py = int(std::round(a.y + (b.y - a.y) * u));
                int halfW = (i == 0) ? 2 : (i == 1 ? 1 : 0);
                DrawRectangle(px - halfW - 1, py, halfW * 2 + 2, 2, cOut);
            }
        }
        for (int i = 0; i < 3; ++i) {
            Vector2 a = sashNodes[i];
            Vector2 b = sashNodes[i + 1];
            for (int s = 0; s <= 4; ++s) {
                float u = float(s) / 4.0f;
                int px = int(std::round(a.x + (b.x - a.x) * u));
                int py = int(std::round(a.y + (b.y - a.y) * u));
                if (i == 0) {
                    DrawRectangle(px - 1, py, 3, 1, cMain);
                    DrawPixel(px - 1, py, cHi);
                    DrawPixel(px + 1, py, cHi);
                } else if (i == 1) {
                    DrawRectangle(px - 1, py, 2, 1, cMain);
                    DrawPixel(px, py, cHi);
                } else {
                    DrawPixel(px, py, s < 3 ? cMain : cHi);
                }
            }
        }
    }

    void draw(const HeroAtlas& atlas, Color tint = WHITE) const {
        float bx = std::round(pos.x);
        float by = std::round(pos.y);

        if (hurtFlash > 0.0f && tint.a == 255) {
            tint = {255, 165, 165, 255};
        }

        // Ground shadow
        DrawEllipse(int(bx), int(by), 7, 2, {18, 14, 26, uint8_t((115 * tint.a) / 255)});

        // Dodge tucked roll
        if (anim == HeroAnim::Dodge) {
            int col = animFrame % 2;
            Vector2 rollPos{bx - HeroAtlas::ANCHOR_X, by - HeroAtlas::ANCHOR_Y + 2.0f};
            DrawTextureRec(atlas.tex, atlas.cellRect(col, 7), rollPos, {215, 200, 240, uint8_t((220 * tint.a) / 255)});
            return;
        }

        // Fall collapse
        if (anim == HeroAnim::Fall) {
            int f = std::clamp(animFrame, 0, 4);
            float angle = float(f) * 20.0f;
            Rectangle src = atlas.cellRect(0, 0);
            DrawTexturePro(atlas.tex, src, {bx, by - 4.0f, 24.0f, 24.0f}, {12.0f, 20.0f}, angle, tint);
            return;
        }

        Vector2 origin{bx - HeroAtlas::ANCHOR_X, by - HeroAtlas::ANCHOR_Y};
        int dirIdx = int(facing);

        float bobY = (anim == HeroAnim::Idle && (idleFrame == 1 || idleFrame == 2)) ? -1.0f : 0.0f;
        float walkBob = (anim == HeroAnim::Walk && (walkFrame == 2 || walkFrame == 5)) ? -1.0f : 0.0f;
        float crouchY = (anim == HeroAnim::Interact) ? 3.0f : 0.0f;
        float recoilX = (anim == HeroAnim::Hurt) ? ((facing == Dir::E) ? -2.0f : (facing == Dir::W ? 2.0f : 0.0f)) : 0.0f;
        float lungeX = (anim == HeroAnim::Melee && animFrame >= 2) ? (aimDir.x * 2.5f) : 0.0f;
        float lungeY = (anim == HeroAnim::Melee && animFrame >= 2) ? (aimDir.y * 1.5f) : 0.0f;

        Vector2 upperOrigin{origin.x + recoilX + lungeX, origin.y + bobY + walkBob + crouchY + lungeY};

        if (facing == Dir::E) drawSash(tint);

        // 1. Legs
        Rectangle legSrc = (anim == HeroAnim::Walk)
            ? atlas.cellRect(walkFrame, 1 + dirIdx)
            : (anim == HeroAnim::Interact)
                ? atlas.cellRect(facing == Dir::E ? 6 : (facing == Dir::W ? 7 : 5), 5)
                : atlas.cellRect(dirIdx, 5);
        DrawTextureRec(atlas.tex, legSrc, {origin.x + recoilX, origin.y + (anim == HeroAnim::Interact ? 1.0f : 0.0f)}, tint);

        // 2. Torso + Head
        DrawTextureRec(atlas.tex, atlas.cellRect(dirIdx, 0), upperOrigin, tint);

        // 3. Arms
        Rectangle armSrc{};
        if (anim == HeroAnim::Cast) {
            if (facing == Dir::S || facing == Dir::N) armSrc = atlas.cellRect(6, 2);
            else if (facing == Dir::E) armSrc = atlas.cellRect(7, 2);
            else armSrc = atlas.cellRect(6, 6);
        } else if (anim == HeroAnim::Melee) {
            bool strike = (animFrame >= 2);
            if (facing == Dir::S || facing == Dir::N) armSrc = atlas.cellRect(strike ? 1 : 0, 6);
            else if (facing == Dir::E) armSrc = atlas.cellRect(strike ? 3 : 2, 6);
            else armSrc = atlas.cellRect(strike ? 5 : 4, 6);
        } else if (facing == Dir::S || facing == Dir::N) {
            int col = 4;
            if (anim == HeroAnim::Walk) {
                if (walkFrame == 0 || walkFrame == 1) col = 5;
                else if (walkFrame == 3 || walkFrame == 4) col = 6;
            }
            armSrc = atlas.cellRect(col, 0);
        } else {
            int row = (facing == Dir::E) ? 3 : 4;
            if (anim != HeroAnim::Walk) armSrc = atlas.cellRect(7, facing == Dir::E ? 0 : 1);
            else if (walkFrame == 0 || walkFrame == 1) armSrc = atlas.cellRect(6, row);
            else if (walkFrame == 3 || walkFrame == 4) armSrc = atlas.cellRect(7, row);
            else armSrc = atlas.cellRect(7, facing == Dir::E ? 0 : 1);
        }
        DrawTextureRec(atlas.tex, armSrc, upperOrigin, tint);

        // 4. Belt pouch on hero's right hip
        if (facing != Dir::W) {
            float pxOff = (facing == Dir::S) ? -5.0f : (facing == Dir::N) ? 4.0f : 0.0f;
            DrawTextureRec(atlas.tex, atlas.cellRect(4, 5), {upperOrigin.x + pxOff, upperOrigin.y}, tint);
        }

        // 5. Sash in front for S, N, W
        if (facing != Dir::E) drawSash(tint);

        // 6. Active Melee Blade & Arc Trail (frames 1..3)
        if (anim == HeroAnim::Melee && animFrame >= 1 && animFrame <= 3) {
            float baseAng = std::atan2(aimDir.y, aimDir.x);
            float sweep = (animFrame - 2) * 0.72f * skillSwingWidth;
            float a0 = baseAng - 0.9f * skillSwingWidth;
            float a1 = baseAng + sweep + 0.35f;
            Vector2 hand{bx + aimDir.x * 6.0f, by - 14.0f + aimDir.y * 4.0f};
            float bladeLen = 15.0f * skillSwingWidth;
            Vector2 tip{hand.x + std::cos(baseAng + sweep) * bladeLen, hand.y + std::sin(baseAng + sweep) * bladeLen};
            DrawLineEx(hand, tip, 2.0f, pal::bone);
            // Sweeping slash arc
            Color arcCol = skillFiery ? pal::amber : pal::bone;
            Color trailCol = skillFiery ? pal::crimson : pal::gold;
            for (int seg = 0; seg < 6; ++seg) {
                float u0 = a0 + (a1 - a0) * (float(seg) / 6.0f);
                float u1 = a0 + (a1 - a0) * (float(seg + 1) / 6.0f);
                float rad = 13.0f * skillSwingWidth;
                DrawLineEx({bx + std::cos(u0) * rad, by - 12.0f + std::sin(u0) * rad},
                           {bx + std::cos(u1) * rad, by - 12.0f + std::sin(u1) * rad},
                           2.2f, seg >= 3 ? arcCol : trailCol);
            }
        }

        // 7. Active Cast Glow (frames 0..2)
        if (anim == HeroAnim::Cast && animFrame <= 2) {
            Color glow = skillFrost ? pal::frost : pal::amber;
            Vector2 castPt{bx + aimDir.x * 8.0f, by - 16.0f + aimDir.y * 4.0f};
            DrawCircleGradient(castPt, 7.0f + animFrame * 2.0f, Fade(glow, 0.55f), Fade(glow, 0.0f));
            DrawPixel(int(castPt.x), int(castPt.y), pal::bone);
        }
    }

    void drawSilhouette(const HeroAtlas& atlas) const {
        draw(atlas, {210, 195, 235, 138});
    }
};

} // namespace hg
