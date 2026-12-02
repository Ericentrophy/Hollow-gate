#pragma once
// Handles roof and tree canopy fade when the hero walks behind tall objects,
// plus reports occlusion state for drawing the hero's foreground silhouette.

#include "art/WorldArt.hpp"

namespace hg {

inline bool updateOcclusion(std::vector<WorldObject>& objects, Rectangle heroRect, float heroY, float dt) {
    bool anyOccluded = false;
    float fadeStep = dt / 0.15f;

    for (auto& obj : objects) {
        bool behind = (heroY < obj.baseY) && (obj.upper.width > 0.0f) &&
                      CheckCollisionRecs(heroRect, obj.upper);
        float target = behind ? 0.40f : 1.0f;
        if (obj.fadeAlpha < target) {
            obj.fadeAlpha = std::min(target, obj.fadeAlpha + fadeStep);
        } else if (obj.fadeAlpha > target) {
            obj.fadeAlpha = std::max(target, obj.fadeAlpha - fadeStep);
        }
        if (behind) anyOccluded = true;
    }
    return anyOccluded;
}

} // namespace hg
