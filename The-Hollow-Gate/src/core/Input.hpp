#pragma once
// Input frame gathering and screen-to-virtual coordinate mapping.
// Ensures hardware input and script-injected test input share the same mapping.

#include "core/Types.hpp"

namespace hg {

struct InputFrame {
    Vector2 move{0.0f, 0.0f};
    Vector2 mouseVirt{-1.0f, -1.0f};
    bool mouseValid = false;
    bool lclick = false;
    bool rclick = false;
    bool ldown = false;
    bool use = false;      // E
    bool esc = false;      // Escape
    bool advance = false;  // Enter
    bool attack = false;   // Space
    bool dodge = false;    // Shift
    bool drink = false;    // Q
    bool pack = false;     // I
    bool journal = false;  // J
    bool tab = false;      // Tab
    bool recall = false;   // T
    bool salvage = false;  // X
    bool save = false;     // F5
    bool load = false;     // F9
    bool mute = false;     // M
    bool debug = false;    // F3
    bool shot = false;     // F12
    int choice = -1;       // 0..5 for keys 1..6
};

inline bool screenToVirt(Vector2 screenPos, Rectangle dst, int scale, Vector2& outVirt) {
    if (scale <= 0 || dst.width <= 0.0f || dst.height <= 0.0f) return false;
    if (!CheckCollisionPointRec(screenPos, dst)) return false;
    outVirt.x = (screenPos.x - dst.x) / float(scale);
    outVirt.y = (screenPos.y - dst.y) / float(scale);
    return true;
}

inline InputFrame gatherHardwareInput(Rectangle dst, int scale) {
    InputFrame in;
    int mx = (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT) ? 1 : 0) -
             (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT) ? 1 : 0);
    int my = (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN) ? 1 : 0) -
             (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP) ? 1 : 0);
    in.move = vecNorm({float(mx), float(my)});

    Vector2 sm = GetMousePosition();
    in.mouseValid = screenToVirt(sm, dst, scale, in.mouseVirt);
    if (in.mouseValid) {
        in.lclick = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
        in.rclick = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
        in.ldown  = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    }
    in.use     = IsKeyPressed(KEY_E);
    in.esc     = IsKeyPressed(KEY_ESCAPE);
    in.advance = IsKeyPressed(KEY_ENTER);
    in.attack  = IsKeyDown(KEY_SPACE);
    in.dodge   = IsKeyPressed(KEY_LEFT_SHIFT) || IsKeyPressed(KEY_RIGHT_SHIFT);
    in.drink   = IsKeyPressed(KEY_Q);
    in.pack    = IsKeyPressed(KEY_I);
    in.journal = IsKeyPressed(KEY_J);
    in.tab     = IsKeyPressed(KEY_TAB);
    in.recall  = IsKeyPressed(KEY_T);
    in.salvage = IsKeyPressed(KEY_X);
    in.save    = IsKeyPressed(KEY_F5);
    in.load    = IsKeyPressed(KEY_F9);
    in.mute    = IsKeyPressed(KEY_M);
    in.debug   = IsKeyPressed(KEY_F3);
    in.shot    = IsKeyPressed(KEY_F12);
    for (int i = 0; i < 6; ++i) {
        if (IsKeyPressed(KEY_ONE + i)) in.choice = i;
    }
    return in;
}

} // namespace hg
