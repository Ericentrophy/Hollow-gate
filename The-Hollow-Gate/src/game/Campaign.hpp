#pragma once
// Campaign progression: outdoor mill story (river herbs + wheel jam OR ridge courier + sluice),
// persistent world consequences (spinning wheel, flour carts, reopened bakery),
// village services, NPC requests/affinity, dungeon floors, and post-ending surveys.

#include "game/Build.hpp"

namespace hg {

struct CampaignState {
    // Outdoor story & discoveries (survive save/reload!)
    int herbsMask = 0;       // 3 river Silverleaf nodes (bits 0..2)
    bool jamCleared = false; // cleared weir driftwood & river stalkers
    bool courierFound = false;
    bool sluiceOpened = false;
    bool watchFireLit = false;
    bool surveyRead = false; // read royal survey stone -> unlocks Floor 2 shortcut
    bool millRestored = false;
    bool ridgeBossDefeated = false;

    // Village progression & services
    std::array<int, 4> trainRanks{}; // HP, ATK, DEF, SPD
    std::array<int, 8> affinity{};   // per NpcRoleId
    std::array<int, 8> questStep{};  // 0=avail, 1=accepted, 2=done
    int townProsperity = 0;          // 0..4 upgrades donated at Town Hall
    bool bakeryFreeMealUsed = false;

    // Dungeon & Ending
    int unlockedFloor = 1; // 1..3
    int selectedFloor = 1; // 1..3
    bool floor2ShortcutOpened = false;
    bool wardenDefeated = false;
    bool surveyActive = false;
    int surveyMod = 0; // 0=none, 1=Swift(+30% spd), 2=Armored(+2 DEF), double drops

    int trainCost(int statIdx) const {
        return std::array{8, 12, 10, 6}[statIdx] + trainRanks[statIdx] * 3;
    }

    int merchantDiscountPct() const {
        return std::min(35, affinity[3] / 4 + townProsperity * 4 + (millRestored ? 10 : 0));
    }

    int price(int baseCoins) const {
        return std::max(1, (baseCoins * (100 - merchantDiscountPct()) + 99) / 100);
    }

    std::string activeGoalText() const {
        if (!millRestored) {
            if (!courierFound && !jamCleared) {
                return "Follow the river south to Wend Mill or climb Greyneedle Ridge.";
            }
            if (courierFound && !sluiceOpened) {
                return "Open the Upstream Sluice (NW ridge) with the Courier Key.";
            }
            return "Clear the jammed weir at Wend Mill to restore flour to Wendmere.";
        }
        if (unlockedFloor == 1 && !wardenDefeated) {
            return "Enter The Hollow Gate east of River Wend (Floor 1: Forgotten Ruins).";
        }
        if (unlockedFloor == 2 && !wardenDefeated) {
            return surveyRead
                ? "Descend Floor 2: Hollow Depths (Look for the Survey Stone maintenance shaft)."
                : "Descend Floor 2: The Hollow Depths beyond the Hollow Gate.";
        }
        if (!wardenDefeated) {
            return "Confront the Warden on Floor 3: The Sealed Chamber.";
        }
        return "The Hollow Gate is sealed. Explore surveys or aid Wendmere.";
    }
};

} // namespace hg
