#pragma once

// Overall screen/flow state
enum class GameState {
    MAIN_MENU,
    PLAYING,
    PAUSED,
    INVENTORY,   // bag/equipment screen (pauses the action)
    LEVEL_UP,    // pick an attribute after gaining a level
    SETTINGS,    // volume / fullscreen options (opened from menu or pause)
    CONTROLS,    // rebind keyboard/mouse bindings (opened from settings)
    CHARMS,      // equip charms within a notch budget (Hollow-Knight style)
    GAME_OVER
};

// Visual and mechanical theme of the current area.
// Surface = bright normal world. Corrupted = Dark Magic has taken hold.
enum class WorldTheme {
    SURFACE,     // warm light, normal enemies
    TRANSITION,  // fog and decay, partially corrupted
    CORRUPTED    // deep dark, full Dark Magic corruption
};
