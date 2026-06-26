#pragma once
#include "raylib.h"

// ── Input abstraction (rebindable keymap + mouse) ────────────────────────────
// The game never reads raw KEY_* / MOUSE_* codes for gameplay anymore; it asks
// for an *Action* ("did the player press Jump?") and this layer resolves it
// through the current bindings. That makes every control rebindable and lets a
// mouse button stand in for a key transparently.
//
// Each action carries TWO bindings — a primary and a secondary — so the classic
// "WASD or arrows", "Z or left-click" feel survives while still being editable.
// A binding is a single int: a raylib KEY_* code, or a mouse button encoded as
// MOUSE_BASE + button so the two namespaces never collide in one int. A binding
// of NONE (0) means "unbound" and is simply ignored.

enum class Action {
    Left,        // move / look left
    Right,       // move / look right
    Up,          // look up · enter doors · menu up
    Down,        // crouch / look down · the pogo down-attack modifier
    Jump,
    Attack,
    Parry,
    Dash,
    Focus,       // channel SOUL to heal
    Inventory,   // open the bag screen
    COUNT
};

struct InputMap {
    // Mouse buttons live above this offset so one int can hold a key OR a mouse
    // button. raylib mouse buttons are 0..6, well clear of any KEY_* value once
    // shifted up here.
    static constexpr int MOUSE_BASE = 1000;
    static constexpr int NONE       = 0;       // unbound

    int primary  [(int)Action::COUNT];
    int secondary[(int)Action::COUNT];

    InputMap() { resetDefaults(); }

    void resetDefaults();

    // Per-frame queries. Each tries the primary then the secondary binding.
    bool down    (Action a) const;   // held this frame
    bool pressed (Action a) const;   // went down this frame (edge)
    bool released(Action a) const;   // went up this frame (edge)

    // Labels for the rebind screen.
    static const char* actionName(Action a);   // "Jump", "Attack", …
    static const char* codeName(int code);      // "Space", "A", "Mouse L", "—", …

    // Rebind capture: returns the first key or mouse button pressed this frame
    // (encoded the same way bindings are), or NONE if nothing was pressed.
    static int pollAnyInput();

    // Helpers used by the single int<->binding scheme.
    static bool isMouse(int code) { return code >= MOUSE_BASE; }
    static bool codeDown   (int code);
    static bool codePressed(int code);
    static bool codeReleased(int code);
};
