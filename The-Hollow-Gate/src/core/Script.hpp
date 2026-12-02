#pragma once
// Deterministic --script autotest harness for verifying movement, combat,
// outdoor mill story, saves/reload, inventory/gem swaps, dungeon floors, and Warden boss.

#include "core/Input.hpp"
#include "world/Camera.hpp"
#include <chrono>
#include <fstream>
#include <sstream>

namespace hg {

struct ScriptSnapshot {
    Vector2 heroPos{};
    bool dialogueOpen = false;
    bool heroOccluded = false;
    bool millRestored = false;
    bool bakeryOpen = false;
    bool wardenDefeated = false;
    int floor = 0; // 0 = outdoor, 1..3 = dungeon
    int enemyCount = 0;
    bool hasNearestEnemy = false;
    Vector2 nearestEnemyPos{};
    GameState state = GameState::Intro;
};

struct ScriptRunner {
    struct Cmd {
        std::string op;
        std::vector<std::string> args;
    };

    bool active = false;
    bool finished = false;
    int exitCode = 0;

    std::vector<Cmd> cmds;
    size_t ip = 0;
    int holdTicksRemaining = 0;
    std::string holdKeys;
    int waitTicksRemaining = 0;
    int fightTicksRemaining = 0;

    Vector2 markedPos{};
    bool hasMark = false;
    int totalExpects = 0;
    int passedExpects = 0;
    std::vector<std::string> logLines;

    std::chrono::steady_clock::time_point startTime{};
    static constexpr double TIMEOUT_SECONDS = 120.0;

    bool pendingWorldRClick = false;
    Vector2 pendingWorldTarget{};
    std::string pendingShotName;

    static std::vector<std::string> splitTokens(const std::string& line) {
        std::istringstream iss(line);
        std::vector<std::string> out;
        std::string tok;
        while (iss >> tok) out.push_back(tok);
        return out;
    }

    bool load(const std::string& path) {
        std::ifstream in(path);
        if (!in) return false;
        cmds.clear();
        std::string line;
        while (std::getline(in, line)) {
            auto hash = line.find('#');
            if (hash != std::string::npos) line = line.substr(0, hash);
            auto toks = splitTokens(line);
            if (toks.empty()) continue;
            Cmd c;
            c.op = toks[0];
            c.args.assign(toks.begin() + 1, toks.end());
            cmds.push_back(std::move(c));
        }
        active = true;
        finished = false;
        ip = 0;
        startTime = std::chrono::steady_clock::now();
        return true;
    }

    void recordExpect(bool ok, const std::string& msg) {
        ++totalExpects;
        if (ok) ++passedExpects;
        logLines.push_back(std::string(ok ? "PASS: " : "FAIL: ") + msg);
    }

    void writeLogAndFinish() {
        if (finished) return;
        finished = true;
        exitCode = totalExpects - passedExpects;
        std::ofstream out("autotest.log", std::ios::trunc);
        for (const auto& l : logLines) out << l << "\n";
        out << "RESULT " << passedExpects << "/" << totalExpects << "\n";
    }

    static void applyKeys(const std::string& keys, InputFrame& frame, bool pressedOnly) {
        std::stringstream ss(keys);
        std::string k;
        int mx = 0, my = 0;
        while (std::getline(ss, k, '+')) {
            if (k == "W" || k == "UP")    my -= 1;
            if (k == "S" || k == "DOWN")  my += 1;
            if (k == "A" || k == "LEFT")  mx -= 1;
            if (k == "D" || k == "RIGHT") mx += 1;
            if (k == "E")      frame.use = true;
            if (k == "Q")      frame.drink = true;
            if (k == "I")      frame.pack = true;
            if (k == "J")      frame.journal = true;
            if (k == "T")      frame.recall = true;
            if (k == "X")      frame.salvage = true;
            if (k == "TAB")    frame.tab = true;
            if (k == "SPACE")  frame.attack = true;
            if (k == "SHIFT")  frame.dodge = true;
            if (k == "ESC" || k == "ESCAPE") frame.esc = true;
            if (k == "ENTER")  frame.advance = true;
            if (k == "F3")     frame.debug = true;
            if (k == "F5")     frame.save = true;
            if (k == "F9")     frame.load = true;
            if (k == "M")      frame.mute = true;
            if (k == "1")      frame.choice = 0;
            if (k == "2")      frame.choice = 1;
            if (k == "3")      frame.choice = 2;
            if (k == "4")      frame.choice = 3;
            if (k == "5")      frame.choice = 4;
            if (k == "6")      frame.choice = 5;
        }
        if (!pressedOnly) {
            frame.move = vecNorm({float(mx), float(my)});
        }
    }

    InputFrame step(const ScriptSnapshot& snap, const GameCamera& cam, Rectangle dst, int scale) {
        InputFrame frame;
        pendingWorldRClick = false;
        pendingShotName.clear();
        if (!active || finished) return frame;

        double elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - startTime).count();
        if (elapsed > TIMEOUT_SECONDS) {
            recordExpect(false, "Script timed out after 120s");
            writeLogAndFinish();
            return frame;
        }

        if (waitTicksRemaining > 0) { --waitTicksRemaining; return frame; }
        if (holdTicksRemaining > 0) { --holdTicksRemaining; applyKeys(holdKeys, frame, false); return frame; }
        if (fightTicksRemaining > 0) {
            --fightTicksRemaining;
            if (!snap.hasNearestEnemy) {
                fightTicksRemaining = 0;
            } else {
                Vector2 v = cam.worldToVirt({snap.nearestEnemyPos.x, snap.nearestEnemyPos.y - 10.0f});
                if (v.x >= 4 && v.x < W - 4 && v.y >= 4 && v.y < H - 4) {
                    frame.mouseVirt = v;
                    frame.mouseValid = true;
                    frame.ldown = true;
                } else {
                    frame.move = vecNorm({snap.nearestEnemyPos.x - snap.heroPos.x, snap.nearestEnemyPos.y - snap.heroPos.y});
                }
                return frame;
            }
        }

        while (ip < cmds.size()) {
            const Cmd& c = cmds[ip++];
            if (c.op == "wait" && !c.args.empty()) {
                int n = std::stoi(c.args[0]);
                if (n > 0) { waitTicksRemaining = n - 1; return frame; }
            } else if (c.op == "hold" && c.args.size() >= 2) {
                holdKeys = c.args[0];
                int n = std::stoi(c.args[1]);
                if (n > 0) { holdTicksRemaining = n - 1; applyKeys(holdKeys, frame, false); return frame; }
            } else if (c.op == "fight_until_clear" && !c.args.empty()) {
                int n = std::stoi(c.args[0]);
                if (n > 0 && snap.hasNearestEnemy) {
                    fightTicksRemaining = n - 1;
                    Vector2 v = cam.worldToVirt({snap.nearestEnemyPos.x, snap.nearestEnemyPos.y - 10.0f});
                    if (v.x >= 4 && v.x < W - 4 && v.y >= 4 && v.y < H - 4) {
                        frame.mouseVirt = v; frame.mouseValid = true; frame.ldown = true;
                    } else {
                        frame.move = vecNorm({snap.nearestEnemyPos.x - snap.heroPos.x, snap.nearestEnemyPos.y - snap.heroPos.y});
                    }
                    return frame;
                }
            } else if (c.op == "press" && !c.args.empty()) {
                applyKeys(c.args[0], frame, true);
                return frame;
            } else if (c.op == "rclick_world" && c.args.size() >= 2) {
                float wx = std::stof(c.args[0]), wy = std::stof(c.args[1]);
                Vector2 v = cam.worldToVirt({wx, wy});
                if (v.x >= 0 && v.x < W && v.y >= 0 && v.y < H) {
                    frame.mouseVirt = v; frame.mouseValid = true; frame.rclick = true;
                } else {
                    pendingWorldRClick = true; pendingWorldTarget = {wx, wy};
                }
                return frame;
            } else if ((c.op == "rclick_screen" || c.op == "lclick_screen" || c.op == "mouse_screen") && c.args.size() >= 2) {
                float sx = std::stof(c.args[0]), sy = std::stof(c.args[1]);
                frame.mouseValid = screenToVirt({sx, sy}, dst, scale, frame.mouseVirt);
                if (c.op == "rclick_screen") frame.rclick = frame.mouseValid;
                if (c.op == "lclick_screen") frame.lclick = frame.mouseValid;
                return frame;
            } else if (c.op == "window" && c.args.size() >= 2) {
                SetWindowSize(std::stoi(c.args[0]), std::stoi(c.args[1]));
                waitTicksRemaining = 2;
                return frame;
            } else if (c.op == "shot" && !c.args.empty()) {
                pendingShotName = c.args[0];
                return frame;
            } else if (c.op == "mark") {
                markedPos = snap.heroPos;
                hasMark = true;
            } else if (c.op == "expect_near" && c.args.size() >= 3) {
                float tx = std::stof(c.args[0]), ty = std::stof(c.args[1]), r = std::stof(c.args[2]);
                float d = dist(snap.heroPos, {tx, ty});
                recordExpect(d <= r, TextFormat("expect_near (%.1f,%.1f) r=%.1f got=(%.2f,%.2f) d=%.2f", tx, ty, r, snap.heroPos.x, snap.heroPos.y, d));
            } else if (c.op == "expect_moved_min" && !c.args.empty()) {
                float minD = std::stof(c.args[0]);
                float d = hasMark ? dist(snap.heroPos, markedPos) : 0.0f;
                recordExpect(hasMark && d >= minD, TextFormat("expect_moved_min %.2f got=%.2f", minD, d));
            } else if (c.op == "expect_dialogue" && !c.args.empty()) {
                bool wantOpen = (c.args[0] == "open");
                recordExpect(snap.dialogueOpen == wantOpen, TextFormat("expect_dialogue %s got=%s", c.args[0].c_str(), snap.dialogueOpen ? "open" : "closed"));
            } else if (c.op == "expect_occluded" && !c.args.empty()) {
                bool want = (c.args[0] == "true");
                recordExpect(snap.heroOccluded == want, TextFormat("expect_occluded %s got=%s", c.args[0].c_str(), snap.heroOccluded ? "true" : "false"));
            } else if (c.op == "expect_mill_restored" && !c.args.empty()) {
                bool want = (c.args[0] == "true");
                recordExpect(snap.millRestored == want, TextFormat("expect_mill_restored %s got=%s", c.args[0].c_str(), snap.millRestored ? "true" : "false"));
            } else if (c.op == "expect_bakery_open" && !c.args.empty()) {
                bool want = (c.args[0] == "true");
                recordExpect(snap.bakeryOpen == want, TextFormat("expect_bakery_open %s got=%s", c.args[0].c_str(), snap.bakeryOpen ? "true" : "false"));
            } else if (c.op == "expect_floor" && !c.args.empty()) {
                int want = std::stoi(c.args[0]);
                recordExpect(snap.floor == want, TextFormat("expect_floor %d got=%d (enemies=%d pos=%.0f,%.0f)", want, snap.floor, snap.enemyCount, snap.heroPos.x, snap.heroPos.y));
            } else if (c.op == "expect_warden_defeated" && !c.args.empty()) {
                bool want = (c.args[0] == "true");
                recordExpect(snap.wardenDefeated == want, TextFormat("expect_warden_defeated %s got=%s", c.args[0].c_str(), snap.wardenDefeated ? "true" : "false"));
            } else if (c.op == "expect_state" && !c.args.empty()) {
                const char* cur = snap.state == GameState::Intro ? "intro" : snap.state == GameState::Explore ? "explore" : snap.state == GameState::Dungeon ? "dungeon" : "ending";
                recordExpect(c.args[0] == cur, TextFormat("expect_state %s got=%s", c.args[0].c_str(), cur));
            } else if (c.op == "expect_screen_to_world" && c.args.size() >= 5) {
                float sx = std::stof(c.args[0]), sy = std::stof(c.args[1]);
                float ex = std::stof(c.args[2]), ey = std::stof(c.args[3]), tol = std::stof(c.args[4]);
                Vector2 virt{};
                bool valid = screenToVirt({sx, sy}, dst, scale, virt);
                Vector2 world = cam.virtToWorld(virt);
                float d = valid ? dist(world, {ex, ey}) : 99999.0f;
                recordExpect(valid && d <= tol, TextFormat("expect_screen_to_world (%.0f,%.0f)->(%.1f,%.1f) got=(%.1f,%.1f) d=%.2f", sx, sy, ex, ey, world.x, world.y, d));
            } else if (c.op == "log") {
                std::string msg;
                for (size_t i = 0; i < c.args.size(); ++i) { if (i) msg += ' '; msg += c.args[i]; }
                logLines.push_back("LOG: " + msg);
            } else if (c.op == "quit") {
                writeLogAndFinish();
                return frame;
            }
        }
        writeLogAndFinish();
        return frame;
    }
};

} // namespace hg
