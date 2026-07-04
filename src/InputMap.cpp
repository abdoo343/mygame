#include "InputMap.h"
#include <cstdio>   // snprintf — fallback label for exotic key codes

// ── Default bindings ─────────────────────────────────────────────────────────
// Primary keeps the long-standing keyboard feel; secondary adds the alternate
// (arrows, the J/K/L cluster) and — importantly — puts Attack/Parry on the
// mouse so the game is playable mouse-first out of the box.
void InputMap::resetDefaults() {
    primary[(int)Action::Left]      = KEY_A;          secondary[(int)Action::Left]      = KEY_LEFT;
    primary[(int)Action::Right]     = KEY_D;          secondary[(int)Action::Right]     = KEY_RIGHT;
    primary[(int)Action::Up]        = KEY_W;          secondary[(int)Action::Up]        = KEY_UP;
    primary[(int)Action::Down]      = KEY_S;          secondary[(int)Action::Down]      = KEY_DOWN;
    primary[(int)Action::Jump]      = KEY_SPACE;      secondary[(int)Action::Jump]      = NONE;
    primary[(int)Action::Attack]    = KEY_J;          secondary[(int)Action::Attack]    = MOUSE_BASE + MOUSE_BUTTON_LEFT;
    primary[(int)Action::Parry]     = KEY_K;          secondary[(int)Action::Parry]     = MOUSE_BASE + MOUSE_BUTTON_RIGHT;
    primary[(int)Action::Dash]      = KEY_LEFT_SHIFT; secondary[(int)Action::Dash]      = KEY_L;
    primary[(int)Action::Focus]     = KEY_F;          secondary[(int)Action::Focus]     = NONE;
    primary[(int)Action::Inventory] = KEY_I;          secondary[(int)Action::Inventory] = KEY_TAB;
}

// ── Single-code resolution (key OR mouse button) ─────────────────────────────
bool InputMap::codeDown(int code) {
    if (code == NONE) return false;
    if (isMouse(code)) return IsMouseButtonDown(code - MOUSE_BASE);
    return IsKeyDown(code);
}
bool InputMap::codePressed(int code) {
    if (code == NONE) return false;
    if (isMouse(code)) return IsMouseButtonPressed(code - MOUSE_BASE);
    return IsKeyPressed(code);
}
bool InputMap::codeReleased(int code) {
    if (code == NONE) return false;
    if (isMouse(code)) return IsMouseButtonReleased(code - MOUSE_BASE);
    return IsKeyReleased(code);
}

// ── Action queries: primary OR secondary ─────────────────────────────────────
bool InputMap::down(Action a) const {
    return codeDown(primary[(int)a]) || codeDown(secondary[(int)a]);
}
bool InputMap::pressed(Action a) const {
    return codePressed(primary[(int)a]) || codePressed(secondary[(int)a]);
}
bool InputMap::released(Action a) const {
    return codeReleased(primary[(int)a]) || codeReleased(secondary[(int)a]);
}

// ── Labels ───────────────────────────────────────────────────────────────────
const char* InputMap::actionName(Action a) {
    switch (a) {
        case Action::Left:      return "Move Left";
        case Action::Right:     return "Move Right";
        case Action::Up:        return "Up / Interact";
        case Action::Down:      return "Down";
        case Action::Jump:      return "Jump";
        case Action::Attack:    return "Attack";
        case Action::Parry:     return "Parry";
        case Action::Dash:      return "Dash";
        case Action::Focus:     return "Focus (heal)";
        case Action::Inventory: return "Inventory";
        default:                return "?";
    }
}

// Human-readable name for a binding code. Covers the keys this game actually
// uses plus the common rebind targets; anything exotic falls back to its number
// so the row is never blank. Mouse buttons get their own short labels.
const char* InputMap::codeName(int code) {
    if (code == NONE) return "—";

    if (isMouse(code)) {
        switch (code - MOUSE_BASE) {
            case MOUSE_BUTTON_LEFT:    return "Mouse L";
            case MOUSE_BUTTON_RIGHT:   return "Mouse R";
            case MOUSE_BUTTON_MIDDLE:  return "Mouse M";
            case MOUSE_BUTTON_SIDE:    return "Mouse 4";
            case MOUSE_BUTTON_EXTRA:   return "Mouse 5";
            default:                   return "Mouse ?";
        }
    }

    // Letters and digits map straight to their glyphs (raylib uses ASCII codes).
    // A small ring of buffers (instead of one static) so several codeName()
    // results can coexist as arguments to one printf-style call — with a single
    // buffer, "J", "K", "F" in one hint line would all alias to the last call.
    static char bufs[8][16];
    static int  bi = 0;
    char* buf = bufs[bi++ & 7];
    if (code >= KEY_A && code <= KEY_Z) { buf[0] = (char)code;            buf[1] = 0; return buf; }
    if (code >= KEY_ZERO && code <= KEY_NINE) { buf[0] = (char)code;      buf[1] = 0; return buf; }

    switch (code) {
        case KEY_SPACE:       return "Space";
        case KEY_ENTER:       return "Enter";
        case KEY_TAB:         return "Tab";
        case KEY_LEFT_SHIFT:  return "L Shift";
        case KEY_RIGHT_SHIFT: return "R Shift";
        case KEY_LEFT_CONTROL:return "L Ctrl";
        case KEY_RIGHT_CONTROL:return "R Ctrl";
        case KEY_LEFT_ALT:    return "L Alt";
        case KEY_RIGHT_ALT:   return "R Alt";
        case KEY_LEFT:        return "Left";
        case KEY_RIGHT:       return "Right";
        case KEY_UP:          return "Up";
        case KEY_DOWN:        return "Down";
        case KEY_BACKSPACE:   return "Backspace";
        case KEY_GRAVE:       return "`";
        case KEY_COMMA:       return ",";
        case KEY_PERIOD:      return ".";
        case KEY_SEMICOLON:   return ";";
        case KEY_SLASH:       return "/";
        default: break;
    }
    snprintf(buf, sizeof(bufs[0]), "Key %d", code);
    return buf;
}

// ── Rebind capture ────────────────────────────────────────────────────────────
// GetKeyPressed() drains raylib's keypress queue (0 when empty); we also scan
// the mouse buttons so a click can be bound. ESC is intentionally NOT returned
// here — the caller treats ESC as "cancel the rebind", never as a binding.
int InputMap::pollAnyInput() {
    int k = GetKeyPressed();
    if (k != 0 && k != KEY_ESCAPE) return k;

    for (int b = MOUSE_BUTTON_LEFT; b <= MOUSE_BUTTON_BACK; b++) {
        if (IsMouseButtonPressed(b)) return MOUSE_BASE + b;
    }
    return NONE;
}
