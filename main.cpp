#include "raylib.h"
#include "GameState.h"
#include "PlayerEntity.h"
#include "EnemyEntity.h"
#include "BossEntity.h"
#include "Tilemap.h"
#include "Player.h"     // RPG stats layer (composition); colors.h-free, raylib-safe
#include "AudioManager.h"
#include "Charms.h"     // Hollow-Knight-style charms (data-only, raylib-safe)
#include "Sins.h"       // Seven-sins content table (data-only, raylib-safe)

#include <vector>
#include <memory>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <fstream>
#include <string>
#include <sstream>
#include <tuple>

// ── Window ───────────────────────────────────────────────────────────────────
static constexpr int   SCREEN_W = 1280;
static constexpr int   SCREEN_H = 720;
static constexpr char  GAME_TITLE[] = "Ashen Depths";
static constexpr int   TARGET_FPS   = 60;

// ── World theme color tables ──────────────────────────────────────────────────
// Each WorldTheme has its own sky gradient (top/bottom) and platform palette.
struct ThemePalette {
    Color skyTop;
    Color skyBot;
    Color platformFill;
    Color platformEdge;
    Color ambientText;
};

static const ThemePalette THEME_PALETTES[] = {
    // SURFACE — warm golden daylight
    {
        {120, 160, 210, 255},   // sky top  (light blue)
        {200, 220, 170, 255},   // sky bot  (warm horizon)
        {80,  110, 55,  255},   // platforms (mossy stone)
        {120, 150, 80,  255},   // platform edge
        {240, 230, 200, 255},   // text tint
    },
    // TRANSITION — cold fog
    {
        {60,  65,  80,  255},
        {90,  85,  100, 255},
        {60,  58,  70,  255},
        {90,  88,  105, 255},
        {180, 175, 190, 255},
    },
    // CORRUPTED — dark magic abyss
    {
        {8,   4,   18,  255},   // near-black purple sky
        {20,  8,   35,  255},
        {30,  20,  50,  255},   // deep stone
        {70,  30,  90,  255},   // corrupted edge glow
        {160, 100, 200, 255},   // dim purple text
    },
};

// ── Drawing helpers ───────────────────────────────────────────────────────────

// Vertical gradient sky — one GPU-interpolated quad instead of the previous
// 720 per-frame DrawLine strips (identical output, far cheaper).
static void drawSky(Color top, Color bot) {
    DrawRectangleGradientV(0, 0, SCREEN_W, SCREEN_H, top, bot);
}

// Corrupted area: pulsing crimson particles (simple circles)
static void drawCorruptionParticles(float time) {
    for (int i = 0; i < 18; i++) {
        float seed = (float)(i * 137);
        float x    = fmodf(seed * 73.1f + time * 18.0f,  (float)SCREEN_W);
        float y    = fmodf(seed * 41.7f + time * 9.0f,   (float)SCREEN_H);
        float r    = 2.0f + sinf(time * 2.0f + seed) * 1.5f;
        unsigned char alpha = (unsigned char)(120 + 80 * sinf(time + seed));
        DrawCircle((int)x, (int)y, r, {140, 30, 60, alpha});
    }
}


// Misty Hollow (Transition): slow drifting banks of pale grey haze — a calmer,
// foggy counterpart to the Corrupted crimson particles.
static void drawFog(float time) {
    for (int i = 0; i < 10; i++) {
        float seed = (float)(i * 197);
        float x = fmodf(seed * 53.0f + time * 22.0f, (float)(SCREEN_W + 240)) - 120.0f;
        float y = fmodf(seed * 29.0f, (float)SCREEN_H);
        float r = 60.0f + 40.0f * sinf(time * 0.4f + seed);
        unsigned char alpha = (unsigned char)(22 + 14 * sinf(time * 0.6f + seed));
        DrawCircle((int)x, (int)y, r, {200, 205, 215, alpha});
    }
}

// HP masks (each icon = 25 HP) + exact health & level/XP, all driven by the
// RPG stats now living on the player via composition.
static void drawHUD(const PlayerEntity& player, WorldTheme theme) {
    const int HP_PER_MASK = 25;
    int cur = player.stats ? player.stats->getCurrentHealth() : 0;
    int mx  = player.stats ? player.stats->getMaxHealth()     : 0;
    int totalMasks  = mx / HP_PER_MASK; if (totalMasks < 1) totalMasks = 1;
    int filledMasks = (cur + HP_PER_MASK - 1) / HP_PER_MASK;   // ceil
    // Cap the icon row so a high-Vitality run can't push masks into the
    // top-center boss HP bar; the exact "cur / max" readout below is the
    // source of truth past the cap.
    const int MAX_MASK_ICONS = 8;
    int shownMasks = totalMasks > MAX_MASK_ICONS ? MAX_MASK_ICONS : totalMasks;

    for (int i = 0; i < shownMasks; i++) {
        bool full  = (i < filledMasks);
        Color fill = full ? (Color){200, 60, 60, 255} : (Color){50, 30, 30, 255};
        DrawCircle(32 + i * 38, 32, 14, fill);
        DrawCircleLines(32 + i * 38, 32, 14, WHITE);
    }
    DrawText(TextFormat("%d / %d", cur, mx), 20, 54, 16, {235, 215, 215, 255});

    // Dash-cooldown pip: trailing the mask row, lit blue when the dash is
    // ready and dimmed while it recharges.
    bool dashReady = player.dashCooldownTimer <= 0.0f;
    int  pipX      = 32 + shownMasks * 38;
    DrawCircle(pipX, 32, 8, dashReady ? (Color){120, 200, 255, 255} : (Color){45, 60, 80, 255});
    DrawCircleLines(pipX, 32, 8, {200, 220, 255, 200});

    // Theme label (debug / atmospheric)
    const char* label =
        (theme == WorldTheme::SURFACE)    ? "~ Surface ~"    :
        (theme == WorldTheme::TRANSITION) ? "~ Misty Hollow ~" :
                                            "~ Corrupted Depths ~";
    DrawText(label, SCREEN_W/2 - MeasureText(label, 18)/2, 12, 18,
             THEME_PALETTES[(int)theme].ambientText);
}

// One-line gameplay controls hint built from the LIVE bindings, so it stays
// correct after a rebind (the old hardcoded string drifted out of date twice).
// codeName's ring of buffers makes the back-to-back calls safe in one snprintf.
static const char* controlsHint(const InputMap& in) {
    static char buf[256];
    snprintf(buf, sizeof(buf),
             "%s Jump | %s Attack (+Down Pogo) | %s Parry | %s Dash | %s Focus | %s Bag | C Charms | M Map | ESC Pause",
             InputMap::codeName(in.primary[(int)Action::Jump]),
             InputMap::codeName(in.primary[(int)Action::Attack]),
             InputMap::codeName(in.primary[(int)Action::Parry]),
             InputMap::codeName(in.primary[(int)Action::Dash]),
             InputMap::codeName(in.primary[(int)Action::Focus]),
             InputMap::codeName(in.primary[(int)Action::Inventory]));
    return buf;
}

// ── Main menu ─────────────────────────────────────────────────────────────────
static void updateDrawMainMenu(GameState& state, bool& running, float time, bool hasSave,
                               const InputMap& controls) {
    // Animated dark background
    drawSky({8, 4, 18, 255}, {20, 8, 35, 255});
    drawCorruptionParticles(time);

    // Title
    const char* title = "ASHEN DEPTHS";
    int titleSize = 72;
    DrawText(title,
             SCREEN_W/2 - MeasureText(title, titleSize)/2, 180,
             titleSize, WHITE);

    // Subtitle
    const char* sub = "A dark world consumed by emotion";
    DrawText(sub, SCREEN_W/2 - MeasureText(sub, 20)/2, 272, 20,
             {160, 100, 200, 255});

    // Prompt (blink every second)
    if ((int)(time * 2) % 2 == 0) {
        const char* start = hasSave ? "Press  ENTER  for a New Game" : "Press  ENTER  to Begin";
        DrawText(start, SCREEN_W/2 - MeasureText(start, 26)/2, 410, 26, YELLOW);
    }
    if (hasSave) {
        const char* cont = "Press  C  to Continue";
        DrawText(cont, SCREEN_W/2 - MeasureText(cont, 22)/2, 448, 22, {150, 220, 170, 255});
    }

    const char* quit = "S — Settings        ESC — Quit";
    DrawText(quit, SCREEN_W/2 - MeasureText(quit, 18)/2, 485, 18,
             {130, 120, 150, 255});

    // Controls hint — built from the live bindings so it survives rebinds.
    static char moveHint[300];
    snprintf(moveHint, sizeof(moveHint), "%s/%s Move  |  %s",
             InputMap::codeName(controls.primary[(int)Action::Left]),
             InputMap::codeName(controls.primary[(int)Action::Right]),
             controlsHint(controls));
    DrawText(moveHint, 20, SCREEN_H - 30, 15, {80, 70, 100, 255});

    if (IsKeyPressed(KEY_ENTER)) state   = GameState::PLAYING;
    if (IsKeyPressed(KEY_ESCAPE)) running = false;
}

// ── Pause overlay ─────────────────────────────────────────────────────────────
static void drawPauseOverlay() {
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, {0, 0, 0, 140});
    const char* txt = "PAUSED";
    DrawText(txt, SCREEN_W/2 - MeasureText(txt, 56)/2, SCREEN_H/2 - 70, 56, WHITE);
    DrawText("Press ESC to Resume",
             SCREEN_W/2 - MeasureText("Press ESC to Resume", 22)/2,
             SCREEN_H/2 + 10, 22, GRAY);
    DrawText("Press S for Settings",
             SCREEN_W/2 - MeasureText("Press S for Settings", 20)/2,
             SCREEN_H/2 + 44, 20, {150, 140, 170, 255});
}

// ── Inventory screen (Phase 4: visual bag + equipment, replaces cin menus) ────
static void drawInventoryScreen(const PlayerEntity& player) {
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, {10, 8, 20, 205});
    const char* t = "INVENTORY";
    DrawText(t, SCREEN_W/2 - MeasureText(t, 40)/2, 48, 40, {235, 225, 255, 255});
    if (!player.stats) return;
    Player* s = player.stats;   // pointee is non-const, so non-const item reads are fine

    const int LX = SCREEN_W/2 - 280;   // left column (bag)
    const int RX = SCREEN_W/2 + 90;    // right column (equipment)

    DrawText(TextFormat("Bag  %d / %d", s->myBag.getCount(), s->myBag.getCapacity()),
             LX, 110, 20, {200, 200, 220, 255});

    int y = 148;
    if (s->myBag.getCount() == 0)
        DrawText("(empty)", LX, y, 20, {150, 150, 160, 255});
    for (int i = 0; i < s->myBag.getCount(); i++) {
        Item* it = s->myBag.getItem(i);
        if (!it) continue;
        const char* typeName =
            it->getType() == ITEM_WEAPON     ? "Weapon"   :
            it->getType() == ITEM_ARMOR      ? "Armor"    :
            it->getType() == ITEM_TALISMAN   ? "Talisman" :
            it->getType() == ITEM_CONSUMABLE ? "Potion"   : "Item";
        DrawText(TextFormat("[%d]  %-18s  %s", i + 1, it->getName().c_str(), typeName),
                 LX, y, 20, {225, 225, 235, 255});
        y += 30;
    }

    DrawText("Equipped bonuses", RX, 110, 20, {200, 220, 255, 255});
    DrawText(TextFormat("ATK  +%d", s->myGear.getBonusDamage()),  RX, 148, 18, {255, 210, 210, 255});
    DrawText(TextFormat("DEF  +%d", s->myGear.getBonusDefense()), RX, 174, 18, {210, 225, 255, 255});
    DrawText(TextFormat("LUCK +%d", s->myGear.getBonusLuck()),    RX, 200, 18, {235, 255, 210, 255});

    const char* hint = "Press 1-9 to use/equip an item   |   I or ESC to close";
    DrawText(hint, SCREEN_W/2 - MeasureText(hint, 18)/2, SCREEN_H - 56, 18, {170, 170, 190, 255});
}

// ── Fullscreen (borderless windowed) ─────────────────────────────────────────
// Use BORDERLESS windowed mode rather than the real GLFW exclusive fullscreen
// (ToggleFullscreen): on Wayland/Linux the exclusive path frequently fails to
// grab the monitor (black screen / no resize / focus loss), whereas borderless
// just sizes the window to the monitor and drops the border, which every
// compositor honours. Idempotent: only toggles when the desired state differs
// from the current FLAG_BORDERLESS_WINDOWED_MODE, so it's safe to call at
// startup and on every user toggle.
static void setFullscreen(bool on) {
    bool isBorderless = IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
    if (on != isBorderless) ToggleBorderlessWindowed();
}

// ── Settings screen (volume / fullscreen; opened from menu or pause) ──────────
static void drawSettingsScreen(const AudioManager& audio, bool fullscreen, int sel) {
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, {8, 6, 18, 215});
    const char* t = "SETTINGS";
    DrawText(t, SCREEN_W/2 - MeasureText(t, 44)/2, 90, 44, {220, 210, 255, 255});

    const int rowX = SCREEN_W/2 - 220;
    const int valX = SCREEN_W/2 + 40;
    int y = 210;
    const int rowH = 60;

    auto bar = [&](int bx, int by, float v){
        const int w = 180, h = 18;
        DrawRectangle(bx, by, w, h, {35, 30, 50, 255});
        DrawRectangle(bx, by, (int)(w * v), h, {150, 110, 220, 255});
        DrawRectangleLines(bx, by, w, h, {120, 110, 150, 255});
        DrawText(TextFormat("%d%%", (int)(v * 100 + 0.5f)), bx + w + 12, by, 18, {200, 200, 220, 255});
    };

    const char* labels[] = { "SFX Volume", "Music Volume", "Mute", "Fullscreen", "Controls", "Back" };
    for (int i = 0; i < 6; i++) {
        bool on = (i == sel);
        Color col = on ? (Color){255, 230, 140, 255} : (Color){190, 185, 205, 255};
        if (on) DrawText(">", rowX - 28, y, 26, col);
        DrawText(labels[i], rowX, y, 26, col);

        if      (i == 0) bar(valX, y + 4, audio.sfxVolume);
        else if (i == 1) bar(valX, y + 4, audio.musicVolume);
        else if (i == 2) DrawText(audio.muted   ? "ON" : "OFF", valX, y, 26, col);
        else if (i == 3) DrawText(fullscreen     ? "ON" : "OFF", valX, y, 26, col);
        else if (i == 4) DrawText("Enter >",      valX, y, 22, col);   // opens rebind screen
        y += rowH;
    }

    const char* hint = "Up/Down select   |   Left/Right adjust   |   Enter on Back, or ESC to close";
    DrawText(hint, SCREEN_W/2 - MeasureText(hint, 18)/2, SCREEN_H - 60, 18, {165, 160, 185, 255});
}

// ── Controls / rebind screen ─────────────────────────────────────────────────
// Lists every gameplay Action with its primary and secondary binding in two
// columns. The cursor is a (row, column) pair; pressing Enter on a cell arms
// `awaitingBind`, after which the next key or mouse button captured by
// InputMap::pollAnyInput() is written into that cell. A reset row restores the
// defaults. All editing happens against the live `controls`; the caller saves
// it to settings.cfg when the screen closes.
static void drawControlsScreen(const InputMap& controls, int sel, int col, bool awaiting) {
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, {8, 6, 18, 230});
    const char* t = "CONTROLS";
    DrawText(t, SCREEN_W/2 - MeasureText(t, 40)/2, 40, 40, {220, 210, 255, 255});

    const int nameX = SCREEN_W/2 - 320;
    const int priX  = SCREEN_W/2 + 30;
    const int secX  = SCREEN_W/2 + 200;
    int y = 110;
    const int rowH = 42;

    DrawText("Primary",   priX, y - 34, 18, {150, 145, 170, 255});
    DrawText("Secondary", secX, y - 34, 18, {150, 145, 170, 255});

    const int N = (int)Action::COUNT;
    for (int i = 0; i < N; i++) {
        bool rowSel = (i == sel);
        Color base = rowSel ? (Color){255, 230, 140, 255} : (Color){190, 185, 205, 255};
        DrawText(InputMap::actionName((Action)i), nameX, y, 22, base);

        // Each binding cell; the selected cell highlights, and shows "<press>"
        // while waiting for capture.
        auto cell = [&](int cx, int code, int thisCol){
            bool cellSel = rowSel && (col == thisCol);
            const char* txt = (cellSel && awaiting) ? "<press>" : InputMap::codeName(code);
            Color cc = cellSel ? (Color){20, 16, 30, 255} : (Color){210, 205, 225, 255};
            if (cellSel) DrawRectangle(cx - 8, y - 4, 150, 30, base);
            DrawText(txt, cx, y, 22, cc);
        };
        cell(priX, controls.primary[i],   0);
        cell(secX, controls.secondary[i], 1);
        y += rowH;
    }

    // Reset-to-defaults row (index N), then the hint.
    bool resetSel = (sel == N);
    Color rcol = resetSel ? (Color){255, 230, 140, 255} : (Color){170, 165, 190, 255};
    if (resetSel) DrawText(">", nameX - 26, y, 22, rcol);
    DrawText("Reset to defaults", nameX, y, 22, rcol);

    const char* hint = awaiting
        ? "Press any key or mouse button…   (ESC cancels)"
        : "Up/Down row  |  Left/Right column  |  Enter rebind  |  ESC back";
    DrawText(hint, SCREEN_W/2 - MeasureText(hint, 18)/2, SCREEN_H - 44, 18, {165, 160, 185, 255});
}

// ── Charms equip screen ───────────────────────────────────────────────────────
// Lists the charm roster with notch cost (as pips), an equipped marker and a
// live notch budget meter. The selected charm's description sits at the bottom.
// Enter toggles equip/unequip (blocked if a charm would overflow the budget).
static void drawCharmsScreen(const CharmLoadout& charms, int sel) {
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, {8, 6, 18, 232});
    const char* t = "CHARMS";
    DrawText(t, SCREEN_W/2 - MeasureText(t, 42)/2, 40, 42, {220, 210, 255, 255});

    // Notch budget meter: filled pips for used, hollow for free.
    int used = charms.notchesUsed();
    int meterX = SCREEN_W/2 - (CharmLoadout::NOTCH_MAX * 26) / 2;
    DrawText("Notches", meterX - 110, 100, 22, {180, 175, 200, 255});
    for (int i = 0; i < CharmLoadout::NOTCH_MAX; i++) {
        Color c = (i < used) ? Color{235, 200, 110, 255} : Color{60, 55, 75, 255};
        DrawCircle(meterX + i * 26 + 8, 110, 9, c);
        DrawCircleLines(meterX + i * 26 + 8, 110, 9, {150, 140, 175, 255});
    }

    int rowX = SCREEN_W/2 - 300;
    int y    = 150;
    const int rowH = 48;
    for (int i = 0; i < CHARM_COUNT; i++) {
        bool on  = (i == sel);
        bool eq  = charms.equipped[i];
        bool own = charms.owned[i];
        Color col = on ? (Color){255, 230, 140, 255} : (Color){195, 190, 210, 255};
        if (!own) col = on ? (Color){150, 140, 160, 255} : (Color){110, 105, 125, 255};
        if (on) DrawText(">", rowX - 26, y, 24, col);

        // Equipped charms get a filled gem; otherwise a hollow socket.
        DrawCircle(rowX + 10, y + 12, 9, eq ? Color{140, 235, 170, 255} : Color{45, 42, 60, 255});
        DrawCircleLines(rowX + 10, y + 12, 9, {150, 140, 175, 255});

        DrawText(CHARMS[i].name, rowX + 34, y, 24, eq ? (Color){180, 245, 200, 255} : col);
        if (!own)
            DrawText("locked - buy at shop", rowX + 250, y + 3, 18, {130, 120, 145, 255});

        // Notch-cost pips on the right.
        int pipX = rowX + 470;
        for (int n = 0; n < CHARMS[i].notch; n++)
            DrawCircle(pipX + n * 18, y + 12, 6, own ? Color{235, 200, 110, 255} : Color{90, 80, 60, 255});
        y += rowH;
    }

    // Description of the highlighted charm.
    if (sel >= 0 && sel < CHARM_COUNT) {
        DrawRectangle(rowX - 4, y + 6, 620, 56, {16, 12, 28, 220});
        DrawText(CHARMS[sel].desc, rowX + 8, y + 18, 20, {200, 195, 220, 255});
    }

    const char* hint = "Up/Down select  |  Enter equip/unequip  |  ESC back";
    DrawText(hint, SCREEN_W/2 - MeasureText(hint, 18)/2, SCREEN_H - 44, 18, {165, 160, 185, 255});
}

// ── Hub shop screen ───────────────────────────────────────────────────────────
// The charm vendor in the hub. Lists every not-yet-owned charm with its price;
// already-owned charms show "owned". Enter buys the highlighted charm if the
// wallet allows. The running coin balance sits at the top.
static void drawShopScreen(const CharmLoadout& charms, int sel, int coins) {
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, {10, 7, 16, 235});
    const char* t = "CHARM VENDOR";
    DrawText(t, SCREEN_W/2 - MeasureText(t, 40)/2, 44, 40, {235, 220, 180, 255});

    const char* wal = TextFormat("Ash: %d", coins);
    DrawText(wal, SCREEN_W/2 - MeasureText(wal, 26)/2, 100, 26, {245, 215, 120, 255});

    int rowX = SCREEN_W/2 - 300;
    int y    = 156;
    const int rowH = 50;
    for (int i = 0; i < CHARM_COUNT; i++) {
        bool on  = (i == sel);
        bool own = charms.owned[i];
        bool afford = coins >= CHARMS[i].price;
        Color col = on ? (Color){255, 230, 140, 255} : (Color){195, 190, 210, 255};
        if (on) DrawText(">", rowX - 26, y, 24, col);
        DrawText(CHARMS[i].name, rowX, y, 24, col);

        if (own) {
            DrawText("owned", rowX + 360, y + 2, 22, {140, 220, 160, 255});
        } else {
            Color pc = afford ? (Color){245, 215, 120, 255} : (Color){170, 90, 90, 255};
            DrawText(TextFormat("%d Ash", CHARMS[i].price), rowX + 360, y + 2, 22, pc);
        }
        y += rowH;
    }

    if (sel >= 0 && sel < CHARM_COUNT) {
        DrawRectangle(rowX - 4, y + 6, 620, 52, {16, 12, 28, 220});
        DrawText(CHARMS[sel].desc, rowX + 8, y + 18, 20, {200, 195, 220, 255});
    }

    const char* hint = "Up/Down select  |  Enter buy  |  ESC leave";
    DrawText(hint, SCREEN_W/2 - MeasureText(hint, 18)/2, SCREEN_H - 44, 18, {165, 160, 185, 255});
}

// ── World map screen ──────────────────────────────────────────────────────────
// Two parts: a horizontal node-graph of the area progression (current node
// pulses, undiscovered areas read "???"), and a minimap of the CURRENT area
// drawn by scaling its solid tiles into a box with the player marked.
static void drawMapScreen(const char* const* areaNames, int areaCount, int current,
                          const bool* visited, const Tilemap& map, Vector2 playerCenter) {
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, {6, 5, 14, 238});
    const char* t = "MAP";
    DrawText(t, SCREEN_W/2 - MeasureText(t, 42)/2, 36, 42, {220, 215, 245, 255});

    // --- Area node graph ---
    int gx0 = SCREEN_W/2 - (areaCount - 1) * 150 / 2;
    int gy  = 150;
    for (int i = 0; i < areaCount; i++) {
        int nx = gx0 + i * 150;
        if (i > 0) DrawLine(gx0 + (i-1)*150, gy, nx, gy, {110, 100, 140, 255});  // connector
        bool disc = visited[i];
        bool cur  = (i == current);
        float pulse = cur ? (0.6f + 0.4f * sinf((float)GetTime() * 4.0f)) : 1.0f;
        Color node = !disc ? Color{50, 48, 64, 255}
                   : cur    ? Color{255, (unsigned char)(210 * pulse), 120, 255}
                            : Color{150, 150, 180, 255};
        DrawCircle(nx, gy, cur ? 16 : 12, node);
        DrawCircleLines(nx, gy, cur ? 16 : 12, {220, 215, 240, 220});
        const char* nm = disc ? areaNames[i] : "???";
        DrawText(nm, nx - MeasureText(nm, 16)/2, gy + 24, 16,
                 cur ? (Color){255, 230, 150, 255} : (Color){190, 185, 210, 255});
    }

    // --- Minimap of the current area ---
    const int boxX = SCREEN_W/2 - 320, boxY = 250, boxW = 640, boxH = 280;
    DrawRectangle(boxX, boxY, boxW, boxH, {12, 10, 24, 255});
    DrawRectangleLines(boxX, boxY, boxW, boxH, {110, 100, 140, 220});
    if (map.width > 0 && map.height > 0) {
        float cw = (float)boxW / map.width;
        float ch = (float)boxH / map.height;
        for (int ty = 0; ty < map.height; ty++)
            for (int tx = 0; tx < map.width; tx++)
                if (map.isSolid(tx, ty))
                    DrawRectangle((int)(boxX + tx * cw), (int)(boxY + ty * ch),
                                  (int)ceilf(cw), (int)ceilf(ch), {70, 80, 110, 255});
        // Player marker.
        float px = boxX + (playerCenter.x / map.pixelWidth())  * boxW;
        float py = boxY + (playerCenter.y / map.pixelHeight()) * boxH;
        DrawCircle((int)px, (int)py, 5, {255, 220, 120, 255});
        DrawCircleLines((int)px, (int)py, 7, {255, 255, 255, 200});
    }

    const char* hint = "Tab: Seven Sins codex   |   M / ESC to close";
    DrawText(hint, SCREEN_W/2 - MeasureText(hint, 18)/2, SCREEN_H - 44, 18, {165, 160, 185, 255});
}

// ── Seven Sins codex (the map screen's second page) ───────────────────────────
// A browsable view of the data-driven SINS table: a row per sin with its accent
// swatch, region and Bright/Dark leaning, plus a detail panel for the selected
// sin (boss, signature enemy, lore). This is the in-game face of the content
// scaffolding the full game will be built on.
static void drawCodexScreen(int sel) {
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, {6, 5, 14, 240});
    const char* t = "THE SEVEN SINS";
    DrawText(t, SCREEN_W/2 - MeasureText(t, 38)/2, 30, 38, {225, 215, 245, 255});

    int rowX = 120, y = 110;
    const int rowH = 50;
    for (int i = 0; i < SIN_COUNT; i++) {
        bool on = (i == sel);
        Color acc = { SINS[i].r, SINS[i].g, SINS[i].b, 255 };
        DrawRectangle(rowX, y + 4, 26, 26, acc);                 // accent swatch
        DrawRectangleLines(rowX, y + 4, 26, 26, {230, 225, 240, 200});
        Color col = on ? (Color){255, 230, 140, 255} : (Color){195, 190, 210, 255};
        if (on) DrawText(">", rowX - 26, y + 4, 24, col);
        DrawText(SINS[i].sin,    rowX + 40,  y + 4, 24, col);
        DrawText(SINS[i].region, rowX + 200, y + 6, 22, {180, 178, 200, 255});
        Color wc = (SINS[i].world[0] == 'B') ? Color{235, 220, 150, 255} : Color{150, 150, 200, 255};
        DrawText(SINS[i].world,  rowX + 470, y + 6, 22, wc);
        y += rowH;
    }

    // Detail panel for the highlighted sin.
    if (sel >= 0 && sel < SIN_COUNT) {
        const SinRegion& s = SINS[sel];
        int px = 120, py = y + 20, pw = SCREEN_W - 240;
        DrawRectangle(px, py, pw, 150, {14, 11, 26, 235});
        DrawRectangleLines(px, py, pw, 150, { s.r, s.g, s.b, 220 });
        DrawText(TextFormat("%s  —  %s", s.sin, s.region), px + 18, py + 14, 26, {245, 235, 255, 255});
        DrawText(TextFormat("Boss: %s", s.boss),               px + 18, py + 52, 20, {220, 200, 210, 255});
        DrawText(TextFormat("Signature foe: %s", s.signatureEnemy), px + 18, py + 78, 20, {200, 215, 220, 255});
        DrawText(TextFormat("World: %s", s.world),             px + 18, py + 104, 20, {200, 200, 225, 255});
        DrawText(s.desc, px + 320, py + 52, 20, {185, 182, 205, 255});
    }

    const char* hint = "Up/Down browse   |   Tab: back to map   |   M / ESC close";
    DrawText(hint, SCREEN_W/2 - MeasureText(hint, 18)/2, SCREEN_H - 36, 18, {165, 160, 185, 255});
}

// ── Hub NPC ───────────────────────────────────────────────────────────────────
// A non-combat character standing in the safe hub. Walk up and press Up/Interact
// to read its line; the vendor opens the shop instead.
struct NPC {
    Vector2     pos;       // top-left, resting on the floor
    const char* name;
    const char* line;      // dialogue shown (ignored for the shop)
    bool        isShop;
    Rectangle rect()      const { return { pos.x, pos.y, 30.0f, 48.0f }; }
    Rectangle talkZone()  const { return { pos.x - 40.0f, pos.y - 10.0f, 110.0f, 70.0f }; }
};

// ── Enemy stat table (seeds the RPG Enemy behind each EnemyEntity) ────────────
// Mirrors the terminal RPG's createEnemies() roster. Each map spawn is seeded
// from this table by index, giving a rough difficulty ramp by spawn order.
struct EnemySeed { int id; const char* name; int hp; int atk; int xp; EnemyKind kind; };
static const EnemySeed ENEMY_TYPES[] = {
    {101, "Slime",            30,  5,  10, EnemyKind::GROUND },
    {102, "Goblin Scout",     50,  10, 15, EnemyKind::HOPPER },
    {103, "Wild Wolf",        40,  15, 20, EnemyKind::GROUND },
    {104, "Bandit Thug",      80,  15, 25, EnemyKind::ARMORED},
    {105, "Orc Warrior",      120, 20, 35, EnemyKind::GROUND },
    {106, "Dark Mage",        60,  30, 40, EnemyKind::FLYER  },
    {107, "Assassin",         70,  40, 50, EnemyKind::HOPPER },
    {108, "Armored Troll",    150, 25, 60, EnemyKind::ARMORED},
    {109, "Fire Demon",       130, 35, 75, EnemyKind::FLYER  },
    {110, "Dragon Hatchling", 200, 50, 100,EnemyKind::FLYER  },
};
static constexpr int ENEMY_TYPE_COUNT = (int)(sizeof(ENEMY_TYPES) / sizeof(ENEMY_TYPES[0]));

// ── World loot pickup (Phase 6) ───────────────────────────────────────────────
// Carries a heap Item until the player walks over it (ownership then moves to
// the bag) or the level is cleared (then it is freed).
struct Pickup {
    Vector2   position = {0.0f, 0.0f};
    Item*     item     = nullptr;
    float     bob      = 0.0f;
    Rectangle rect() const { return { position.x - 12.0f, position.y - 12.0f, 24.0f, 24.0f }; }
};

// ── Entry point ───────────────────────────────────────────────────────────────
int main() {
    srand((unsigned)time(nullptr));

    InitWindow(SCREEN_W, SCREEN_H, GAME_TITLE);
    SetTargetFPS(TARGET_FPS);
    SetExitKey(KEY_NULL);   // ESC must NOT quit — we use it for pause / closing menus
                            // (the window still closes via its close button / WM).

    // Virtual-resolution render target. The whole game is drawn at a fixed
    // SCREEN_W x SCREEN_H into this texture, then blitted (scaled, letterboxed)
    // to the actual window. This is what makes fullscreen correct: in borderless
    // mode the window grows to the monitor, but the game keeps rendering at its
    // design resolution and we just stretch the final image to fit — no UI/HUD
    // (which is laid out in fixed 1280x720 coordinates) ends up bunched in a
    // corner. Bilinear filtering keeps the upscale from looking blocky.
    RenderTexture2D screenTarget = LoadRenderTexture(SCREEN_W, SCREEN_H);
    SetTextureFilter(screenTarget.texture, TEXTURE_FILTER_BILINEAR);

    AudioManager audio;
    audio.init();   // no-op-safe if there's no audio device

    // Game objects
    GameState  gameState  = GameState::MAIN_MENU;
    WorldTheme worldTheme = WorldTheme::SURFACE;
    bool running = true;

    // ── Settings (persisted to settings.cfg in the working dir) ────────────────
    int       settingsSel    = 0;                    // selected row on the SETTINGS screen
    GameState settingsReturn = GameState::MAIN_MENU; // where to go when it closes
    bool      fullscreen     = false;

    // Rebindable controls. Defaults are set in the constructor; loadSettings may
    // overwrite individual bindings from disk.
    InputMap  controls;
    int       controlsSel    = 0;       // selected action row on the CONTROLS screen
    int       controlsCol    = 0;       // 0 = primary binding, 1 = secondary binding
    bool      awaitingBind   = false;   // true while capturing the next key/button

    auto loadSettings = [&]() {
        std::ifstream f("settings.cfg");
        if (!f.is_open()) return;
        std::string k;
        while (f >> k) {
            if (k == "bind") {                       // bind <action> <primary> <secondary>
                int idx, p, s;
                if (f >> idx >> p >> s && idx >= 0 && idx < (int)Action::COUNT) {
                    controls.primary[idx]   = p;
                    controls.secondary[idx] = s;
                }
            } else {                                 // every other key is "<name> <float>"
                float v;
                if (!(f >> v)) break;
                if      (k == "sfx")        audio.sfxVolume   = v;
                else if (k == "music")      audio.musicVolume = v;
                else if (k == "mute")       audio.muted       = (v != 0.0f);
                else if (k == "fullscreen") fullscreen        = (v != 0.0f);
            }
        }
    };
    auto saveSettings = [&]() {
        std::ofstream f("settings.cfg");
        if (!f.is_open()) return;
        f << "sfx "        << audio.sfxVolume   << "\n"
          << "music "      << audio.musicVolume << "\n"
          << "mute "       << (audio.muted ? 1 : 0)  << "\n"
          << "fullscreen " << (fullscreen   ? 1 : 0) << "\n";
        for (int i = 0; i < (int)Action::COUNT; i++)
            f << "bind " << i << " " << controls.primary[i]
              << " "     << controls.secondary[i] << "\n";
    };

    loadSettings();
    audio.applyMusicVolume();
    if (fullscreen) setFullscreen(true);   // borderless — reliable on Wayland

    PlayerEntity player;
    std::vector<EnemyEntity> enemies;
    std::vector<Pickup>      pickups;
    BossEntity   boss;                   // The First Corruption — active only on a 'B' map
    float parryFlashTimer = 0.0f;
    float checkpointFlashTimer = 0.0f;   // brief "Checkpoint reached" flash
    float bossVictoryFlashTimer = 0.0f;  // "THE CORRUPTION RECEDES" banner on the kill

    // ── Game-feel "juice" ──────────────────────────────────────────────────────
    // Screen shake: addShake takes the max of any pending shake so a small jolt
    // can't cut a bigger one short. Magnitude fades out as the timer drains.
    float shakeMag   = 0.0f;
    float shakeTimer = 0.0f;
    auto addShake = [&](float mag, float dur){
        if (mag > shakeMag)   shakeMag   = mag;
        if (dur > shakeTimer) shakeTimer = dur;
    };
    // Hit-stop: a few frozen frames on impact. While > 0 the PLAYING update is
    // skipped (draw still runs), holding the frame on screen for a punchy hit.
    float hitStopTimer = 0.0f;

    // SFX edge-tracking: fire a one-shot on the rising edge of an action rather
    // than every frame it's held. prevVelY catches the jump/wall-jump impulse.
    bool  sfxWasAttacking = false;
    bool  sfxWasDashing   = false;
    float prevVelY        = 0.0f;

    // ── Focus / Soul (Hollow-Knight style heal) ────────────────────────────────
    // Landing hits charges SOUL; holding F while grounded and still channels it
    // into a heal. The channel is interruptible — moving, leaving the ground, or
    // taking a hit cancels it, so healing is a deliberate, risky commitment.
    int   soul          = 0;
    const int SOUL_MAX      = 99;
    const int FOCUS_COST    = 33;   // soul spent per heal

    // --- Posture / deflect tuning (Sekiro-style) ---
    const float POSTURE_PER_DEFLECT = 40.0f;  // a deflect chips ~40% of the meter (≈3 to break)
    const float POSTURE_PER_HIT     = 8.0f;   // aggression contributes a little too
    const int   DEATHBLOW_MULT      = 3;      // damage multiplier on a staggered foe
    float focusTimer    = 0.0f;
    float focusFlashTimer = 0.0f;   // brief burst on a completed heal

    // Base combat values; charms adjust these into the "effective" vars below
    // (recomputed by applyCharms whenever the equipped set changes).
    const int   BASE_SOUL_PER_HIT = 11;   // SOUL gained per landed hit
    const int   BASE_FOCUS_HEAL   = 25;   // HP restored per Focus channel
    const float BASE_FOCUS_TIME   = 0.9f; // channel time to complete a heal
    const float BASE_MOVE_SPEED   = 285.0f;  // mirrors PlayerEntity's default
    const float BASE_ATTACK_CD    = 0.32f;   // mirrors PlayerEntity's default
    int   soulPerHit  = BASE_SOUL_PER_HIT;
    int   focusHeal   = BASE_FOCUS_HEAL;
    float focusTime   = BASE_FOCUS_TIME;
    int   charmNailDmg = 0;                  // flat nail bonus from charms

    // Charm loadout + the routine that folds its effects into the live values.
    CharmLoadout charms;
    int charmsSel = 0;                       // selected row on the CHARMS screen
    auto applyCharms = [&]() {
        CharmEffects fx = charms.effects();
        charmNailDmg          = fx.nailDamage;
        soulPerHit            = BASE_SOUL_PER_HIT + fx.soulPerHit;
        focusHeal             = BASE_FOCUS_HEAL   + fx.focusHealBonus;
        focusTime             = BASE_FOCUS_TIME   * fx.focusTimeMult;
        player.moveSpeed      = BASE_MOVE_SPEED   * fx.moveSpeedMult;
        player.attackCooldown = BASE_ATTACK_CD    * fx.attackCdMult;
    };
    applyCharms();   // initialise effective values (no charms equipped yet)

    // ── Currency ("Ash", the world's tarnished coin) ───────────────────────────
    // Dropped by slain enemies — stronger foes drop more. Persists across deaths
    // (saved with the run). Spent at shops (a later feature).
    int   coins         = 0;
    float coinFlashTimer = 0.0f;    // brief "+N" gold popup on a pickup
    int   coinFlashAmt   = 0;

    // Respawn anchor for the active level. Defaults to the level's player spawn
    // (set in spawnInto) and advances to a checkpoint once one is touched.
    Vector2 respawnPoint    = {0.0f, 0.0f};
    int     activeCheckpoint = -1;       // index into map->checkpoints, -1 = none

    // Spikes & doors. `lastSafePos` trails the player's footing on safe ground so a
    // spike touch can bounce them back out instead of trapping them in the hazard
    // (Hollow-Knight style). `atDoor` is set each update so the DRAW pass can show
    // the "enter" prompt.
    Vector2 lastSafePos     = {0.0f, 0.0f};
    bool    atDoor          = false;
    int     atNPC           = -1;        // index of the hub NPC in talk range, or -1
    float   portalTimer     = 0.0f;      // dwell charge while standing in a portal
    const float PORTAL_DWELL = 0.55f;    // seconds in the portal before it pulls you through
    const int SPIKE_DAMAGE  = 20;        // contact damage per spike touch (one mask-ish)

    // The player's RPG stats live in a heap Player (owns inventory/equipment);
    // PlayerEntity holds a non-owning pointer to it (composition).
    auto playerStats = std::make_unique<Player>(1, "Ashen Wanderer",
                                                0.0f, 0.0f, 0.0f, 0.0f,
                                                /*hp*/100, /*atk*/25,
                                                /*invCapacity*/8, /*luck*/0,
                                                /*startPotions*/0);   // V2: no potions — soul-only heal
    player.stats = playerStats.get();

    // Story-gated abilities (dash / wall-jump / pogo). Locked at the start; the
    // prototype unlocks them on first entry to a new area (a stand-in for the
    // story beats that will grant them in the finished game). Owned here so they
    // ride along in the save file.
    Abilities abilities;
    player.abilities = &abilities;
    float       abilityFlashTimer = 0.0f;     // "Ability unlocked" banner timer
    const char* abilityFlashName  = "";       // which ability the banner names

    // Grant the abilities tied to an area index (idempotent — only the first
    // visit actually unlocks, and only then do we flash + chime). The hub (0) and
    // Surface (1) grant nothing; Misty Hollow (2) grants the Dash; the Corrupted
    // Depths (3) grant Wall-Jump and the Pogo.
    auto unlockForArea = [&](int idx) {
        if (idx == 2) {
            if (abilities.unlock(0)) { abilityFlashName = "Dash";     abilityFlashTimer = 2.4f; audio.play(Sfx::LEVELUP); }
        } else if (idx == 3) {
            if (abilities.unlock(1)) { abilityFlashName = "Wall Jump"; abilityFlashTimer = 2.4f; audio.play(Sfx::LEVELUP); }
            if (abilities.unlock(2)) { abilityFlashName = "Pogo";      abilityFlashTimer = 2.4f; audio.play(Sfx::LEVELUP); }
        }
    };

    // Load levels (fall back to a flat default if a file is missing)
    Tilemap hubMap, surfaceMap, transitionMap, corruptedMap;
    if (!hubMap.loadFromFile("assets/levels/hub.txt"))               hubMap.loadDefault();
    if (!surfaceMap.loadFromFile("assets/levels/surface.txt"))       surfaceMap.loadDefault();
    if (!transitionMap.loadFromFile("assets/levels/transition.txt")) transitionMap.loadDefault();
    if (!corruptedMap.loadFromFile("assets/levels/corrupted.txt"))   corruptedMap.loadDefault();

    // Ordered area progression: Hub → Surface → Misty Hollow → Corrupted Depths.
    // The Hub is a safe town (no enemies) with NPCs and the charm vendor. A door
    // advances one step and wraps; each area carries its own WorldTheme.
    Tilemap*   areas[4]      = { &hubMap, &surfaceMap, &transitionMap, &corruptedMap };
    WorldTheme areaThemes[4] = { WorldTheme::SURFACE, WorldTheme::SURFACE,
                                 WorldTheme::TRANSITION, WorldTheme::CORRUPTED };
    const int  AREA_COUNT    = 4;
    const char* AREA_NAMES[4] = { "The Hub", "Surface", "Misty Hollow", "Corrupted Depths" };
    bool areaVisited[4] = { false, false, false, false };   // for the map screen
    auto areaIndex = [&](Tilemap* m) -> int {
        for (int i = 0; i < AREA_COUNT; i++) if (areas[i] == m) return i;
        return 0;
    };
    Tilemap* map = &hubMap;   // the run begins in the safe hub

    // Hub NPCs (only drawn / interactable while in the hub). Resting on the floor
    // row (y = 15*40 = 600, so top = 600 - 48 = 552).
    std::vector<NPC> hubNPCs = {
        { {720.0f, 552.0f}, "Wanderer",
          "The black magic feeds on greed. Seven sins, seven depths below.", false },
        { {1320.0f, 552.0f}, "Charm Vendor",
          "", true },
    };
    int   shopSel = 0;                 // selected row on the SHOP screen
    const char* dialogueName = "";     // active NPC line (DIALOGUE state)
    const char* dialogueLine = "";
    int   mapPage  = 0;                // MAP screen: 0 = world map, 1 = Seven Sins codex
    int   codexSel = 0;                // selected sin on the codex page

    // Re-seed the enemies and clear loot for a map WITHOUT touching the player
    // position or the respawn anchor. Used both by spawnInto and by the
    // checkpoint-respawn path (which must keep the player where it is).
    auto resetEnemiesAndPickups = [&](Tilemap* m) {
        for (Pickup& p : pickups) delete p.item;   // free any uncollected drops
        pickups.clear();

        // Seed kinds by AREA so the whole roster is actually seen across the run
        // (each level only has a few spawns). Surface (1) draws the gentle types
        // 0-2 (no shields); Misty Hollow (2) draws 3-5, which introduces the
        // ARMORED and FLYER kinds — by design, this is exactly where the Dash
        // unlocks, giving the player the tool to deal with them; Corrupted (3)
        // draws the toughest 6-8. A deflect (available from the start) or a
        // back-dash break an armored guard, so none of this is a damage wall.
        enemies.clear();
        int areaI      = areaIndex(m);
        int seedOffset = (areaI <= 1) ? 0 : (areaI - 1) * 3;   // Surface(1)->0, Hollow(2)->3, Corrupted(3)->6
        for (size_t i = 0; i < m->enemySpawns.size(); i++) {
            const EnemySeed& s = ENEMY_TYPES[(i + seedOffset) % ENEMY_TYPE_COUNT];
            enemies.emplace_back();
            EnemyEntity& e = enemies.back();
            e.position = { m->enemySpawns[i].x,
                           m->enemySpawns[i].y - e.height };   // rest on the ground tile
            e.stats.emplace(s.id, s.name, 0.0f, 0.0f, 0.0f, 0.0f, s.hp, s.atk, s.xp);
            e.kind     = s.kind;
            e.shielded = (s.kind == EnemyKind::ARMORED);       // armored start with the guard up
            if (s.kind == EnemyKind::FLYER) e.position.y -= 120.0f;   // start aloft
            if (s.kind == EnemyKind::FLYER) e.detectRange = 420.0f;   // flyers see a bit farther
        }

        // Boss: only this map's 'B' marker activates it. Reset to full HP/phase 1
        // and rested on its ground tile; otherwise leave it inactive (skipped).
        boss = BossEntity{};                  // fresh state (clears HP/phase/projectiles)
        if (m->hasBoss) {
            boss.active   = true;
            boss.position = { m->bossSpawn.x,
                              m->bossSpawn.y - boss.height };   // rest on the ground tile
        }
    };

    // Place the player at the level spawn and seed one enemy per spawn marker.
    // A fresh level/theme starts with the player spawn as the fallback respawn.
    auto spawnInto = [&](Tilemap* m) {
        player.position = m->playerSpawn;
        player.velocity = {0.0f, 0.0f};
        player.onGround = false;
        respawnPoint     = m->playerSpawn;
        lastSafePos      = m->playerSpawn;
        activeCheckpoint = -1;
        resetEnemiesAndPickups(m);
        unlockForArea(areaIndex(m));   // grant this area's story abilities (once)
        areaVisited[areaIndex(m)] = true;   // mark discovered for the map
    };
    spawnInto(map);

    // ── Save / Load ────────────────────────────────────────────────────────────
    // The run's progression (stats, soul, bag, gear, which level + checkpoint) is
    // written to a flat, human-readable savegame.txt. Auto-saved when a checkpoint
    // is touched; loaded via "Continue" on the main menu. Equipment is restored by
    // its bonus values (the player's effective power is preserved exactly).
    auto saveGame = [&]() {
        if (!playerStats) return;
        std::ofstream f("savegame.txt");
        if (!f.is_open()) return;
        Player* s = playerStats.get();
        int mapId = areaIndex(map);
        f << "level "      << s->getLevel()                 << "\n"
          << "xp "         << s->getExperience()            << "\n"
          << "xpnext "     << s->getExperienceToNextLevel() << "\n"
          << "hp "         << s->getCurrentHealth()         << "\n"
          << "maxhp "      << s->getMaxHealth()             << "\n"
          << "atk "        << s->getAttackPowerRaw()        << "\n"
          << "armor "      << s->getArmor()                 << "\n"
          << "luck "       << s->getLuckBonus()             << "\n"
          << "soul "       << soul                          << "\n"
          << "coins "      << coins                         << "\n"
          << "map "        << mapId                         << "\n"
          << "checkpoint " << activeCheckpoint              << "\n"
          << "geardmg "    << s->myGear.getBonusDamage()    << "\n"
          << "geardef "    << s->myGear.getBonusDefense()   << "\n"
          << "gearluck "   << s->myGear.getBonusLuck()      << "\n"
          << "abilities "  << (abilities.dash ? 1 : 0) << " "
                           << (abilities.wallJump ? 1 : 0) << " "
                           << (abilities.pogo ? 1 : 0)     << "\n";
        f << "charms";
        for (int i = 0; i < CHARM_COUNT; i++) f << " " << (charms.equipped[i] ? 1 : 0);
        f << "\n";
        f << "owned";
        for (int i = 0; i < CHARM_COUNT; i++) f << " " << (charms.owned[i] ? 1 : 0);
        f << "\n";
        f << "visited";
        for (int i = 0; i < AREA_COUNT; i++) f << " " << (areaVisited[i] ? 1 : 0);
        f << "\n";
        f << "bag "        << s->myBag.getCount()           << "\n";
        for (int i = 0; i < s->myBag.getCount(); i++) {
            Item* it = s->myBag.getItem(i);
            if (!it) continue;
            int stat = 0;
            switch (it->getType()) {
                case ITEM_WEAPON:     stat = ((Weapon*)it)->getDamage();        break;
                case ITEM_ARMOR:      stat = ((Armor*)it)->getDefense();        break;
                case ITEM_CONSUMABLE: stat = ((Consumable*)it)->getHealAmount(); break;
                case ITEM_TALISMAN:   stat = ((Talisman*)it)->getLuckBoost();   break;
                default: break;
            }
            f << "item " << (int)it->getType() << " " << stat << " " << it->getName() << "\n";
        }
    };

    auto loadGame = [&]() -> bool {
        std::ifstream f("savegame.txt");
        if (!f.is_open()) return false;

        int level = 1, xp = 0, xpnext = 100, hp = 100, maxhp = 100, atk = 25;
        int armorv = 5, luckv = 0, soulv = 0, coinsv = 0, mapId = 0, cp = -1;
        int gdmg = 0, gdef = 0, gluck = 0;
        int abDash = 0, abWall = 0, abPogo = 0;   // saved ability unlock flags
        std::vector<std::tuple<int, int, std::string>> bagItems;   // type, stat, name

        std::string line;
        while (std::getline(f, line)) {
            std::istringstream ls(line);
            std::string k; ls >> k;
            if      (k == "level")      ls >> level;
            else if (k == "xp")         ls >> xp;
            else if (k == "xpnext")     ls >> xpnext;
            else if (k == "hp")         ls >> hp;
            else if (k == "maxhp")      ls >> maxhp;
            else if (k == "atk")        ls >> atk;
            else if (k == "armor")      ls >> armorv;
            else if (k == "luck")       ls >> luckv;
            else if (k == "soul")       ls >> soulv;
            else if (k == "coins")      ls >> coinsv;
            else if (k == "map")        ls >> mapId;
            else if (k == "checkpoint") ls >> cp;
            else if (k == "geardmg")    ls >> gdmg;
            else if (k == "geardef")    ls >> gdef;
            else if (k == "gearluck")   ls >> gluck;
            else if (k == "abilities")  ls >> abDash >> abWall >> abPogo;
            else if (k == "charms") {
                for (int i = 0; i < CHARM_COUNT; i++) {
                    int v = 0;
                    if (ls >> v) charms.equipped[i] = (v != 0);
                }
            }
            else if (k == "owned") {
                for (int i = 0; i < CHARM_COUNT; i++) {
                    int v = 0;
                    if (ls >> v) charms.owned[i] = (v != 0);
                }
            }
            else if (k == "visited") {
                for (int i = 0; i < AREA_COUNT; i++) {
                    int v = 0;
                    if (ls >> v) areaVisited[i] = (v != 0);
                }
            }
            else if (k == "item") {
                int ty = 0, stat = 0; ls >> ty >> stat;
                std::string nm; std::getline(ls, nm);
                if (!nm.empty() && nm[0] == ' ') nm.erase(0, 1);
                bagItems.emplace_back(ty, stat, nm);
            }
            // "bag" count line is informational; we just trust the item lines.
        }

        Player* s = playerStats.get();
        if (!s) return false;

        s->loadProgress(level, xp, xpnext, hp, maxhp, atk, armorv, luckv);

        // Replace the starting bag (delete owned items, then refill from the save).
        while (s->myBag.getCount() > 0) { delete s->myBag.getItem(0); s->myBag.removeItem(0); }
        for (auto& bi : bagItems) {
            int ty = std::get<0>(bi), stat = std::get<1>(bi);
            const std::string& nm = std::get<2>(bi);
            Item* it = nullptr;
            switch (ty) {
                case ITEM_WEAPON:     it = new Weapon(0,     nm.empty() ? "Weapon"   : nm, "Saved", stat); break;
                case ITEM_ARMOR:      it = new Armor(0,      nm.empty() ? "Armor"    : nm, "Saved", stat); break;
                case ITEM_CONSUMABLE: it = new Consumable(0, nm.empty() ? "Potion"   : nm, "Saved", stat); break;
                case ITEM_TALISMAN:   it = new Talisman(0,   nm.empty() ? "Talisman" : nm, "Saved", stat); break;
                default: break;
            }
            if (it) s->myBag.addItem(it);
        }

        // Equipment is rebuilt from the saved bonuses (slots start empty, so the
        // returned "old" item is always null).
        if (gdmg  > 0) { delete s->myGear.equipWeapon(new Weapon(0,   "Worn Blade", "Saved", gdmg)); }
        if (gdef  > 0) { delete s->myGear.equipArmor(new Armor(0,     "Worn Mail",  "Saved", gdef)); }
        if (gluck > 0) { delete s->myGear.equipTalisman(new Talisman(0,"Worn Charm","Saved", gluck)); }

        // Restore unlocked abilities before spawning, so spawnInto's area grant
        // sees them as already-unlocked and doesn't fire a spurious banner.
        abilities.dash     = (abDash != 0);
        abilities.wallJump = (abWall != 0);
        abilities.pogo     = (abPogo != 0);

        // World: pick the saved level + theme, spawn, then restore the checkpoint.
        if (mapId < 0 || mapId >= AREA_COUNT) mapId = 0;
        map        = areas[mapId];
        worldTheme = areaThemes[mapId];
        spawnInto(map);
        abilityFlashTimer = 0.0f;   // never flash from a load
        applyCharms();              // fold the restored charm loadout into live stats
        soul  = soulv;
        coins = coinsv;
        if (cp >= 0 && cp < (int)map->checkpoints.size()) {
            activeCheckpoint = cp;
            Vector2 c = map->checkpoints[cp];
            respawnPoint    = { c.x, c.y - player.height };
            player.position = respawnPoint;
        }
        return true;
    };

    bool hasSave = std::ifstream("savegame.txt").good();

    // Camera centered on player, clamped to level bounds
    Camera2D cam = {};
    cam.zoom   = 1.0f;
    cam.offset = {SCREEN_W / 2.0f, SCREEN_H / 2.0f};

    float gameTime = 0.0f;

    // ── Game Loop ─────────────────────────────────────────────────────────────
    while (!WindowShouldClose() && running) {
        float dt = GetFrameTime();
        gameTime += dt;

        audio.update();   // pump the active music stream

        // Ambient music follows the world: dark drone on the menu and in the
        // Corrupted depths, a warm pad on the Surface. playMusic no-ops when the
        // requested track already matches the current one.
        if (gameState == GameState::MAIN_MENU)
            audio.playMusic(MusicTrack::CORRUPTED);
        else
            audio.playMusic(worldTheme == WorldTheme::SURFACE    ? MusicTrack::SURFACE    :
                            worldTheme == WorldTheme::TRANSITION ? MusicTrack::TRANSITION :
                                                                   MusicTrack::CORRUPTED);

        const ThemePalette& pal = THEME_PALETTES[(int)worldTheme];

        // ── UPDATE ────────────────────────────────────────────────────────────
        if (gameState == GameState::PLAYING) {
          if (hitStopTimer > 0.0f) {
            // Frozen on impact: tick the freeze down and skip the gameplay update
            // entirely this frame. The world is still drawn below (held frame),
            // and the shake/flash decays in the DRAW section keep running.
            hitStopTimer -= dt;
          } else {
            player.handleInput(dt, controls);
            player.applyPhysics(dt);
            player.collideWithMap(dt, *map);

            // ── SFX on the rising edge of each action this frame ────────────────
            if (player.isAttacking() && !sfxWasAttacking) audio.play(Sfx::ATTACK);
            if (player.isDashing()   && !sfxWasDashing)   audio.play(Sfx::DASH);
            // The jump/wall-jump impulse: velocity snaps strongly upward in one
            // frame, so catch that transition rather than the held state.
            if (player.velocity.y < -300.0f && prevVelY > -100.0f) audio.play(Sfx::JUMP);
            sfxWasAttacking = player.isAttacking();
            sfxWasDashing   = player.isDashing();
            prevVelY        = player.velocity.y;

            // HP at the top of damage resolution — used below so a hit this frame
            // can cancel an in-progress Focus channel.
            int hpAtFrameStart = player.stats ? player.stats->getCurrentHealth() : 0;

            // ── Spikes: contact damage + bounce to last safe footing ────────────
            // A slightly inset probe so a graze along the edge doesn't trigger;
            // the body must really be in the spikes. While standing safely on the
            // ground we record that footing so a spike touch can throw the player
            // back to it instead of leaving them pinned in the hazard. A dash or an
            // active i-frame window passes through unscathed (the dodge identity).
            {
                Rectangle pr = player.getRect();
                Rectangle spikeProbe = { pr.x + 6.0f, pr.y + 6.0f,
                                         pr.width - 12.0f, pr.height - 12.0f };
                bool onSpikes = map->overlapsSpike(spikeProbe);
                if (player.onGround && !onSpikes) lastSafePos = player.position;

                // Boko on spikes: a down-attack from above bounces off them
                // (Hollow-Knight pogo) instead of taking the hit — resolved before
                // the contact-damage check so it takes priority.
                if (player.isDownAttacking() && !player.attackHitLanded &&
                    map->overlapsSpike(player.getAttackHitbox())) {
                    player.pogoBounce();
                    player.attackHitLanded = true;
                    audio.play(Sfx::PARRY);
                }
                else if (onSpikes && !player.isInvulnerable()) {
                    int before = player.stats ? player.stats->getCurrentHealth() : 0;
                    player.receiveHit(SPIKE_DAMAGE);          // armor mitigates; grants i-frames
                    if (player.stats && player.stats->getCurrentHealth() < before) {
                        addShake(9.0f, 0.25f);
                        hitStopTimer = fmaxf(hitStopTimer, 0.08f);
                        audio.play(Sfx::HURT);
                    }
                    player.position = lastSafePos;            // throw back onto safe ground
                    player.velocity = {0.0f, 0.0f};
                    player.onGround = false;
                }
            }

            // ── Portals: WALK INTO a 'D' tile and dwell briefly to be pulled
            // through to the next area (no key press — it's a portal, not a door).
            // portalTimer charges while overlapping; at PORTAL_DWELL it fires. The
            // 'P' spawn is never on a portal, so arriving never instantly re-triggers.
            atDoor = map->overlapsDoor(player.getRect());
            if (atDoor) {
                portalTimer += dt;
                if (portalTimer >= PORTAL_DWELL) {
                    audio.play(Sfx::DOOR);
                    int idx    = (areaIndex(map) + 1) % AREA_COUNT;   // advance one area, wrapping
                    map        = areas[idx];
                    worldTheme = areaThemes[idx];
                    spawnInto(map);
                    atDoor      = false;
                    portalTimer = 0.0f;
                }
            } else {
                portalTimer = 0.0f;   // stepped out before it fired
            }

            // ── Hub NPCs: walk up + press Up/Interact to talk or open the shop ──
            atNPC = -1;
            if (areaIndex(map) == 0) {           // NPCs only exist in the hub
                for (size_t n = 0; n < hubNPCs.size(); n++) {
                    if (CheckCollisionRecs(hubNPCs[n].talkZone(), player.getRect())) {
                        atNPC = (int)n;
                        if (controls.pressed(Action::Up) && !atDoor) {
                            if (hubNPCs[n].isShop) {
                                shopSel = 0;
                                gameState = GameState::SHOP;
                            } else {
                                dialogueName = hubNPCs[n].name;
                                dialogueLine = hubNPCs[n].line;
                                gameState = GameState::DIALOGUE;
                            }
                            audio.play(Sfx::UI_CONFIRM);
                        }
                        break;
                    }
                }
            }

            // Camera tracks player center, clamped so we never show past the map
            float halfW = SCREEN_W * 0.5f, halfH = SCREEN_H * 0.5f;
            float cx = player.position.x + player.width  * 0.5f;
            float cy = player.position.y + player.height * 0.5f;
            float maxX = fmaxf(halfW, map->pixelWidth()  - halfW);
            float maxY = fmaxf(halfH, map->pixelHeight() - halfH);
            cam.target = { fminf(fmaxf(cx, halfW), maxX),
                           fminf(fmaxf(cy, halfH), maxY) };

            // F1 cycles forward through the area progression. DEBUG ONLY: it
            // also fires each area's ability unlock, so it must live on a
            // function key where a stray gameplay press can't leak progression
            // (it used to sit on T, one slip away from WASD).
            if (IsKeyPressed(KEY_F1)) {
                int idx    = (areaIndex(map) + 1) % AREA_COUNT;
                map        = areas[idx];
                worldTheme = areaThemes[idx];
                spawnInto(map);
            }

            // Enemy AI + combat, for every enemy on the map
            Vector2 playerCenter = { player.position.x + player.width  * 0.5f,
                                     player.position.y + player.height * 0.5f };
            for (EnemyEntity& e : enemies) {
                e.update(dt, *map, playerCenter);
                if (!e.alive()) continue;

                // Enemy strike -> player. A Sekiro-style deflect builds the
                // enemy's posture instead of immediately stunning it; filling the
                // meter breaks the posture into a long, open STAGGER.
                if (e.isStriking() && !e.strikeLanded &&
                    CheckCollisionRecs(e.getAttackHitbox(), player.getRect())) {
                    // Snapshot health so we can tell a REAL hit (health dropped)
                    // from an evade (dash/i-frame: receiveHit returns false but no
                    // damage was dealt) — only a real hit earns shake + hit-stop.
                    int  before  = player.stats ? player.stats->getCurrentHealth() : 0;
                    bool parried = player.receiveHit(e.getAttackDamage());
                    e.strikeLanded = true;
                    if (parried) {
                        if (e.shielded) e.breakShield();    // deflecting drops the guard
                        bool broke = e.addPosture(POSTURE_PER_DEFLECT);
                        // Shove the enemy back a touch so a deflect reads physically.
                        e.applyKnockback((e.position.x < player.position.x ? -1.0f : 1.0f) * 140.0f);
                        parryFlashTimer = 0.7f;
                        if (broke) {                       // posture shattered -> stagger
                            e.breakPosture();
                            addShake(11.0f, 0.32f);
                            hitStopTimer = fmaxf(hitStopTimer, 0.12f);
                            audio.play(Sfx::ENEMY_DIE);    // a heavier "crack" cue
                        } else {                           // a clean deflect
                            addShake(7.0f, 0.20f);
                            hitStopTimer = fmaxf(hitStopTimer, 0.07f);
                            audio.play(Sfx::PARRY);
                        }
                    } else if (player.stats && player.stats->getCurrentHealth() < before) {
                        addShake(9.0f, 0.25f);            // a real hit landed
                        hitStopTimer = fmaxf(hitStopTimer, 0.08f);
                        audio.play(Sfx::HURT);
                    }
                }
            }

            // ── Boss: update + boss-attacks-the-player ──────────────────────────
            // Only when active and still alive (a dead boss keeps updating so its
            // corpse fade ticks, but it deals no damage).
            if (boss.active) {
                boss.update(dt, *map, playerCenter);

                if (boss.alive()) {
                    // A small helper: resolve ONE boss-hit against the player with
                    // the same real-hit idiom as the enemy strike — snapshot HP,
                    // and only earn shake/hit-stop if the player actually took
                    // damage (dash/i-frame/parry evades it). `guard` is the
                    // per-attack "already hit this swing" flag so one lunge/shock
                    // can't tick damage every frame.
                    auto bossHit = [&](int dmg, bool& guard) {
                        if (guard) return;
                        guard = true;
                        int  before  = player.stats ? player.stats->getCurrentHealth() : 0;
                        bool parried = player.receiveHit(dmg);
                        if (parried) {
                            parryFlashTimer = 0.7f;
                            addShake(8.0f, 0.22f);
                            hitStopTimer = fmaxf(hitStopTimer, 0.07f);
                            audio.play(Sfx::PARRY);
                        } else if (player.stats && player.stats->getCurrentHealth() < before) {
                            addShake(10.0f, 0.28f);       // a real boss hit landed
                            hitStopTimer = fmaxf(hitStopTimer, 0.09f);
                            audio.play(Sfx::HURT);
                        }
                    };

                    // Lunge body contact (guarded by boss.swingHit — one hit/lunge).
                    if (boss.isLungeActive() &&
                        CheckCollisionRecs(boss.lungeHitbox(), player.getRect()))
                        bossHit(boss.contactDamage, boss.swingHit);

                    // Slam descent: the falling body crushes on contact, before it
                    // lands and spawns the shockwave (also one hit, swingHit guard).
                    if (boss.isSlamFalling() &&
                        CheckCollisionRecs(boss.rect(), player.getRect()))
                        bossHit(boss.slamDamage, boss.swingHit);

                    // Shockwave: one tick per wave (guarded by boss.shockHit).
                    if (boss.shockActive &&
                        CheckCollisionRecs(boss.shockRect(), player.getRect()))
                        bossHit(boss.shockDamage, boss.shockHit);

                    // Projectiles: each bolt hits at most once, then is spent so it
                    // is culled next frame (keeps the volley fair and bounded).
                    for (BossProjectile& pr : boss.projectiles) {
                        if (pr.spent) continue;
                        if (CheckCollisionRecs(pr.rect(), player.getRect())) {
                            bool dummy = false;           // each projectile is its own one-shot
                            bossHit(boss.projDamage, dummy);
                            pr.spent = true;
                        }
                    }
                }
            }

            // Player nail -> the first enemy it overlaps this swing.
            // Damage = attackPower + weapon bonus, doubled on a crit (via stats).
            if (player.isAttacking() && !player.attackHitLanded) {
                for (EnemyEntity& e : enemies) {
                    if (!e.alive()) continue;
                    if (CheckCollisionRecs(player.getAttackHitbox(), e.rect())) {
                        float pcx = player.position.x + player.width * 0.5f;
                        // ARMORED front guard: a normal nail clangs off (no damage),
                        // but a Boko pogo punches through and breaks the shield.
                        if (e.blocksFrontalHit(pcx)) {
                            if (player.isDownAttacking()) {
                                e.breakShield();
                                player.pogoBounce();
                                audio.play(Sfx::PARRY);
                            } else {
                                audio.play(Sfx::ENEMY_HIT);   // metallic clang, no damage
                                addShake(3.0f, 0.10f);
                            }
                            player.attackHitLanded = true;
                            break;   // the swing is spent on the shield
                        }
                        bool crit = false;
                        int  dmg  = player.stats ? player.stats->rollAttackDamage(crit) : 1;
                        dmg += charmNailDmg;                          // charm: Sharpened Nail etc.
                        // Deathblow: a staggered foe takes amplified damage on the
                        // next hit, which also spends the open window.
                        bool deathblow = e.staggered;
                        if (deathblow) { dmg *= DEATHBLOW_MULT; e.staggered = false; }
                        else           { e.addPosture(POSTURE_PER_HIT); }   // aggression chips posture
                        e.receiveDamage(dmg);
                        player.attackHitLanded = true;
                        hitStopTimer = fmaxf(hitStopTimer, deathblow ? 0.12f : 0.045f);
                        if (deathblow) addShake(10.0f, 0.30f);        // meaty deathblow jolt
                        audio.play(e.alive() ? Sfx::ENEMY_HIT : Sfx::ENEMY_DIE);
                        if (soul < SOUL_MAX) soul = (soul + soulPerHit > SOUL_MAX) ? SOUL_MAX : soul + soulPerHit;
                        if (player.isDownAttacking()) player.pogoBounce();   // Boko: bounce off the foe

                        // Kill: a punchy jolt + a coin drop scaled by the foe's
                        // toughness (no XP/leveling in V2 — progression is charms +
                        // story-gated abilities; potions are gone, soul-only heal).
                        if (!e.alive()) {
                            addShake(5.0f, 0.16f);                    // enemy died — punchy kill jolt
                            int reward = 3 + e.getMaxHP() / 10;       // stronger enemies drop more
                            coins += reward;
                            coinFlashAmt   = reward;
                            coinFlashTimer = 1.2f;

                            // Occasional GEAR drop (weapon/armor/talisman only —
                            // V2 has no potions, healing is soul-only). Stats
                            // scale gently with the foe's toughness so later
                            // areas drop meaningfully better gear.
                            if (GetRandomValue(0, 99) < 18) {
                                int tier = 1 + e.getMaxHP() / 60;
                                Item* drop = nullptr;
                                switch (GetRandomValue(0, 2)) {
                                    case 0:  drop = new Weapon (0, "Ashen Blade",   "Dropped by a foe", 2 + tier * 2); break;
                                    case 1:  drop = new Armor  (0, "Ashen Plate",   "Dropped by a foe", 1 + tier);     break;
                                    default: drop = new Talisman(0, "Ashen Trinket","Dropped by a foe", 2 + tier);     break;
                                }
                                Pickup p;
                                p.position = { e.position.x + e.width  * 0.5f,
                                               e.position.y + e.height * 0.5f };
                                p.item = drop;
                                pickups.push_back(p);
                            }
                        }
                        break;   // one enemy per swing
                    }
                }
            }

            // Player nail -> boss (only if the swing didn't already land on an
            // enemy — one hit per swing, same guard as the enemy loop). The boss
            // is big, so this is the common target inside the arena.
            if (boss.active && boss.alive() &&
                player.isAttacking() && !player.attackHitLanded &&
                CheckCollisionRecs(player.getAttackHitbox(), boss.rect())) {
                bool crit = false;
                int  dmg  = player.stats ? player.stats->rollAttackDamage(crit) : 1;
                dmg += charmNailDmg;                              // charm: Sharpened Nail etc.
                bool wasAlive = boss.alive();
                boss.receiveDamage(dmg);
                player.attackHitLanded = true;
                hitStopTimer = fmaxf(hitStopTimer, 0.05f);
                addShake(crit ? 7.0f : 4.0f, 0.16f);
                audio.play(Sfx::BOSS_HIT);
                if (soul < SOUL_MAX) soul = (soul + soulPerHit > SOUL_MAX) ? SOUL_MAX : soul + soulPerHit;
                if (player.isDownAttacking()) player.pogoBounce();   // Boko: bounce off the boss

                // Boss defeated: a strong jolt, a victory flash, and a big purse.
                if (wasAlive && !boss.alive() && player.stats) {
                    coins += 100;
                    coinFlashAmt   = 100;
                    coinFlashTimer = 1.5f;
                    bossVictoryFlashTimer = 3.0f;
                    addShake(16.0f, 0.55f);
                    hitStopTimer = fmaxf(hitStopTimer, 0.12f);
                    audio.play(Sfx::BOSS_DIE);
                }
            }

            // ── Focus: hold F (grounded + still) to channel SOUL into a heal ────
            // The channel cancels on movement, leaving the ground, attacking,
            // dashing, parrying, or taking a hit this frame — a real commitment.
            {
                bool moving = controls.down(Action::Left) || controls.down(Action::Right);
                bool notFull = player.stats &&
                               player.stats->getCurrentHealth() < player.stats->getMaxHealth();
                bool hpDropped = player.stats &&
                                 player.stats->getCurrentHealth() < hpAtFrameStart;
                bool canFocus = controls.down(Action::Focus) && player.onGround && !moving &&
                                !player.isDashing() && !player.isAttacking() &&
                                !player.isParrying() && soul >= FOCUS_COST &&
                                notFull && !hpDropped;
                if (canFocus) {
                    focusTimer += dt;
                    if (focusTimer >= focusTime) {
                        soul -= FOCUS_COST;
                        player.stats->heal(focusHeal);
                        focusTimer      = 0.0f;
                        focusFlashTimer = 0.8f;
                        audio.play(Sfx::FOCUS);
                    }
                } else {
                    focusTimer = 0.0f;
                }
            }

            // Checkpoint activation: touching a not-yet-active shrine moves the
            // respawn anchor there, heals the player to full, and flashes once.
            for (size_t i = 0; i < map->checkpoints.size(); i++) {
                if (activeCheckpoint == (int)i) continue;
                Vector2 cp = map->checkpoints[i];   // {pixelX, groundTopY}
                Rectangle shrine = { cp.x, cp.y - 48.0f, 32.0f, 48.0f };
                if (CheckCollisionRecs(shrine, player.getRect())) {
                    activeCheckpoint = (int)i;
                    respawnPoint = { cp.x, cp.y - player.height };
                    if (player.stats) player.stats->heal(player.stats->getMaxHealth());
                    checkpointFlashTimer = 1.2f;
                    audio.play(Sfx::CHECKPOINT);
                    saveGame();           // auto-save the run at every shrine
                    hasSave = true;       // a Continue is now available
                }
            }

            // Collect loot the player walks over (only if the bag has room)
            for (size_t i = 0; i < pickups.size(); ) {
                pickups[i].bob += dt;
                bool canHold = player.stats &&
                               player.stats->myBag.getCount() < player.stats->myBag.getCapacity();
                if (canHold && CheckCollisionRecs(pickups[i].rect(), player.getRect())) {
                    player.stats->pickUpItem(pickups[i].item);   // ownership -> bag
                    pickups.erase(pickups.begin() + i);
                    audio.play(Sfx::PICKUP);
                } else {
                    i++;   // bag full or not touching -> leave it on the ground
                }
            }

            // Game over when the player's health is gone. (No leveling in V2.)
            if (player.stats && !player.stats->checkAlive())
                gameState = GameState::GAME_OVER;

            if      (IsKeyPressed(KEY_ESCAPE))        gameState = GameState::PAUSED;
            else if (controls.pressed(Action::Inventory)) gameState = GameState::INVENTORY;
            else if (IsKeyPressed(KEY_C))             { charmsSel = 0; gameState = GameState::CHARMS; }
            else if (IsKeyPressed(KEY_M))             { gameState = GameState::MAP; audio.play(Sfx::UI_CONFIRM); }
          }   // end live (non-frozen) PLAYING update
        }
        else if (gameState == GameState::MAP) {
            if (IsKeyPressed(KEY_TAB)) { mapPage = 1 - mapPage; audio.play(Sfx::UI_MOVE); }
            if (mapPage == 1) {        // Seven Sins codex page
                if (IsKeyPressed(KEY_UP))   { codexSel = (codexSel + SIN_COUNT - 1) % SIN_COUNT; audio.play(Sfx::UI_MOVE); }
                if (IsKeyPressed(KEY_DOWN)) { codexSel = (codexSel + 1) % SIN_COUNT;             audio.play(Sfx::UI_MOVE); }
            }
            if (IsKeyPressed(KEY_M) || IsKeyPressed(KEY_ESCAPE)) gameState = GameState::PLAYING;
        }
        else if (gameState == GameState::CHARMS) {
            if (IsKeyPressed(KEY_UP))   { charmsSel = (charmsSel + CHARM_COUNT - 1) % CHARM_COUNT; audio.play(Sfx::UI_MOVE); }
            if (IsKeyPressed(KEY_DOWN)) { charmsSel = (charmsSel + 1) % CHARM_COUNT;               audio.play(Sfx::UI_MOVE); }
            if (IsKeyPressed(KEY_ENTER)) {
                bool wasEquipped = charms.equipped[charmsSel];
                if (wasEquipped || charms.canEquip(charmsSel)) {
                    charms.toggle(charmsSel);
                    applyCharms();                 // fold the new set into the live stats
                    saveGame();                    // persist the loadout
                    audio.play(Sfx::UI_CONFIRM);
                } else {
                    audio.play(Sfx::HURT);         // not enough notches
                }
            }
            if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_C)) gameState = GameState::PLAYING;
        }
        else if (gameState == GameState::SHOP) {
            if (IsKeyPressed(KEY_UP))   { shopSel = (shopSel + CHARM_COUNT - 1) % CHARM_COUNT; audio.play(Sfx::UI_MOVE); }
            if (IsKeyPressed(KEY_DOWN)) { shopSel = (shopSel + 1) % CHARM_COUNT;               audio.play(Sfx::UI_MOVE); }
            if (IsKeyPressed(KEY_ENTER)) {
                if (charms.owned[shopSel]) {
                    audio.play(Sfx::UI_MOVE);                  // already owned
                } else if (coins >= CHARMS[shopSel].price) {
                    coins -= CHARMS[shopSel].price;
                    charms.owned[shopSel] = true;
                    saveGame();                                // persist the purchase
                    audio.play(Sfx::PICKUP);
                } else {
                    audio.play(Sfx::HURT);                     // can't afford
                }
            }
            if (IsKeyPressed(KEY_ESCAPE)) { gameState = GameState::PLAYING; audio.play(Sfx::UI_CONFIRM); }
        }
        else if (gameState == GameState::DIALOGUE) {
            if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_ESCAPE) || controls.pressed(Action::Up))
                gameState = GameState::PLAYING;
        }
        else if (gameState == GameState::PAUSED) {
            if      (IsKeyPressed(KEY_ESCAPE)) gameState = GameState::PLAYING;
            else if (IsKeyPressed(KEY_S)) {
                settingsReturn = GameState::PAUSED;
                settingsSel    = 0;
                gameState      = GameState::SETTINGS;
                audio.play(Sfx::UI_CONFIRM);
            }
        }
        else if (gameState == GameState::INVENTORY) {
            if (controls.pressed(Action::Inventory) || IsKeyPressed(KEY_ESCAPE)) {
                gameState = GameState::PLAYING;
            } else if (player.stats) {
                // Number keys use a consumable or equip anything else.
                for (int k = KEY_ONE; k <= KEY_NINE; k++) {
                    if (!IsKeyPressed(k)) continue;
                    int sel = k - KEY_ONE;
                    if (sel < player.stats->myBag.getCount()) {
                        Item* it = player.stats->myBag.getItem(sel);
                        if (it) {
                            if (it->getType() == ITEM_CONSUMABLE) player.stats->useItemFromBag(sel);
                            else                                  player.stats->equipItemFromBag(sel);
                        }
                    }
                    break;
                }
            }
        }
        else if (gameState == GameState::GAME_OVER) {
            if (IsKeyPressed(KEY_ENTER)) {
                // Respawn at the active checkpoint (or the level spawn if none was
                // touched), KEEPING all progress: level, XP, and inventory persist.
                if (player.stats) player.stats->respawn();   // revive + full heal
                player.position = respawnPoint;
                player.velocity = {0.0f, 0.0f};
                player.onGround = false;
                soul       = 0;                // soul is lost on death
                focusTimer = 0.0f;
                resetEnemiesAndPickups(map);   // re-seed enemies / clear loot in place
                gameState = GameState::PLAYING;
            }
        }
        else if (gameState == GameState::MAIN_MENU) {
            // ENTER/ESC are handled in updateDrawMainMenu (draw phase); here we
            // catch the Settings shortcut and "Continue" (load a saved run).
            if (IsKeyPressed(KEY_S)) {
                settingsReturn = GameState::MAIN_MENU;
                settingsSel    = 0;
                gameState      = GameState::SETTINGS;
                audio.play(Sfx::UI_CONFIRM);
            } else if (hasSave && IsKeyPressed(KEY_C)) {
                if (loadGame()) {
                    audio.play(Sfx::UI_CONFIRM);
                    gameState = GameState::PLAYING;
                }
            }
        }
        else if (gameState == GameState::SETTINGS) {
            if (IsKeyPressed(KEY_UP))   { settingsSel = (settingsSel + 5) % 6; audio.play(Sfx::UI_MOVE); }
            if (IsKeyPressed(KEY_DOWN)) { settingsSel = (settingsSel + 1) % 6; audio.play(Sfx::UI_MOVE); }

            bool left  = IsKeyPressed(KEY_LEFT);
            bool right = IsKeyPressed(KEY_RIGHT);
            if (settingsSel == 0) {                 // SFX volume
                if (right) audio.sfxVolume = fminf(1.0f, audio.sfxVolume + 0.1f);
                if (left)  audio.sfxVolume = fmaxf(0.0f, audio.sfxVolume - 0.1f);
                if (left || right) audio.play(Sfx::UI_MOVE);   // preview at the new level
            } else if (settingsSel == 1) {          // Music volume
                if (right) audio.musicVolume = fminf(1.0f, audio.musicVolume + 0.1f);
                if (left)  audio.musicVolume = fmaxf(0.0f, audio.musicVolume - 0.1f);
                if (left || right) audio.applyMusicVolume();
            } else if (settingsSel == 2) {          // Mute toggle
                if (left || right) { audio.muted = !audio.muted; audio.applyMusicVolume(); audio.play(Sfx::UI_MOVE); }
            } else if (settingsSel == 3) {          // Fullscreen toggle
                if (left || right) { fullscreen = !fullscreen; setFullscreen(fullscreen); audio.play(Sfx::UI_CONFIRM); }
            } else if (settingsSel == 4) {          // Controls » open the rebind screen
                if (IsKeyPressed(KEY_ENTER)) {
                    controlsSel = 0; controlsCol = 0; awaitingBind = false;
                    gameState = GameState::CONTROLS;
                    audio.play(Sfx::UI_CONFIRM);
                }
            } else if (settingsSel == 5) {          // Back
                if (IsKeyPressed(KEY_ENTER)) { saveSettings(); audio.play(Sfx::UI_CONFIRM); gameState = settingsReturn; }
            }
            if (IsKeyPressed(KEY_ESCAPE)) { saveSettings(); gameState = settingsReturn; }
        }
        else if (gameState == GameState::CONTROLS) {
            const int N = (int)Action::COUNT;       // action rows; row N == "Reset to defaults"
            if (awaitingBind) {
                // Capturing a new binding: ESC cancels, anything else is written
                // into the selected cell. pollAnyInput() already filters ESC out.
                if (IsKeyPressed(KEY_ESCAPE)) { awaitingBind = false; audio.play(Sfx::UI_MOVE); }
                else {
                    int code = InputMap::pollAnyInput();
                    if (code != InputMap::NONE) {
                        if (controlsCol == 0) controls.primary[controlsSel]   = code;
                        else                  controls.secondary[controlsSel] = code;
                        awaitingBind = false;
                        audio.play(Sfx::UI_CONFIRM);
                    }
                }
            } else {
                if (IsKeyPressed(KEY_UP))   { controlsSel = (controlsSel + N) % (N + 1); audio.play(Sfx::UI_MOVE); }
                if (IsKeyPressed(KEY_DOWN)) { controlsSel = (controlsSel + 1) % (N + 1); audio.play(Sfx::UI_MOVE); }
                if (IsKeyPressed(KEY_LEFT))  controlsCol = 0;
                if (IsKeyPressed(KEY_RIGHT)) controlsCol = 1;
                if (IsKeyPressed(KEY_ENTER)) {
                    if (controlsSel == N) {                 // Reset to defaults
                        controls.resetDefaults();
                        audio.play(Sfx::UI_CONFIRM);
                    } else {                                // arm capture for this cell
                        awaitingBind = true;
                        audio.play(Sfx::UI_MOVE);
                    }
                }
                if (IsKeyPressed(KEY_ESCAPE)) {             // back to settings (and persist)
                    saveSettings();
                    gameState = GameState::SETTINGS;
                    audio.play(Sfx::UI_CONFIRM);
                }
            }
        }

        // ── DRAW ──────────────────────────────────────────────────────────────
        // Everything renders into the fixed-size virtual target first…
        BeginTextureMode(screenTarget);
        ClearBackground(BLACK);

        if (gameState == GameState::MAIN_MENU) {
            updateDrawMainMenu(gameState, running, gameTime, hasSave, controls);
        }
        else if ((gameState == GameState::SETTINGS || gameState == GameState::CONTROLS)
                 && settingsReturn == GameState::MAIN_MENU) {
            // Settings/controls opened from the menu: atmospheric backdrop + panel.
            drawSky({8, 4, 18, 255}, {20, 8, 35, 255});
            drawCorruptionParticles(gameTime);
            if (gameState == GameState::CONTROLS)
                drawControlsScreen(controls, controlsSel, controlsCol, awaitingBind);
            else
                drawSettingsScreen(audio, fullscreen, settingsSel);
        }
        else {
            // Sky background (drawn outside camera so it fills screen)
            drawSky(pal.skyTop, pal.skyBot);

            if      (worldTheme == WorldTheme::CORRUPTED)  drawCorruptionParticles(gameTime);
            else if (worldTheme == WorldTheme::TRANSITION) drawFog(gameTime);

            // Screen shake: jitter the (already clamped) camera target by a random
            // offset, then fade the magnitude out. Runs every drawn frame — so it
            // keeps shaking and decaying even during a hit-stop freeze. The live
            // PLAYING update recomputes cam.target from scratch next frame, so the
            // jitter never accumulates into permanent drift. We shake a local copy
            // and leave cam.target itself as the clean clamped value.
            Camera2D shakenCam = cam;
            if (shakeTimer > 0.0f) {
                shakenCam.target.x += GetRandomValue(-100, 100) / 100.0f * shakeMag;
                shakenCam.target.y += GetRandomValue(-100, 100) / 100.0f * shakeMag;
                shakeTimer -= dt;
                shakeMag   -= shakeMag * dt * 6.0f;   // ease the intensity toward zero
                if (shakeTimer <= 0.0f) { shakeTimer = 0.0f; shakeMag = 0.0f; }
                if (shakeMag   <  0.0f) shakeMag = 0.0f;
            }

            BeginMode2D(shakenCam);
                map->draw(pal.platformFill, pal.platformEdge, shakenCam.target, SCREEN_W, SCREEN_H);

                // Checkpoint shrines: a stone post with a banner. Lit gold when
                // active, dim stone otherwise. Drawn under enemies/player.
                for (size_t i = 0; i < map->checkpoints.size(); i++) {
                    Vector2 cp  = map->checkpoints[i];        // {pixelX, groundTopY}
                    bool    lit = (activeCheckpoint == (int)i);
                    float   px  = cp.x;
                    float   topY = cp.y - 48.0f;
                    Color post   = lit ? Color{120, 95, 50, 255}  : Color{70, 70, 80, 255};
                    Color banner = lit ? Color{255, 210, 90, 255} : Color{90, 90, 105, 255};
                    DrawRectangle((int)(px + 12), (int)topY, 6, 48, post);          // post
                    DrawRectangle((int)(px + 18), (int)topY + 4, 14, 12, banner);   // banner
                    DrawCircle((int)(px + 15), (int)topY - 2, 4, banner);           // finial
                }

                // Portals: a swirling gate at each 'D' tile. The one the player is
                // charging brightens and grows a filling ring as the dwell completes.
                for (const Vector2& d : map->doors) {
                    float cx = d.x + map->tileSize * 0.5f;
                    float cy = d.y + map->tileSize * 0.5f - 12.0f;
                    float charge = atDoor ? fminf(1.0f, portalTimer / PORTAL_DWELL) : 0.0f;
                    float wob = 4.0f * sinf((float)GetTime() * 3.0f);
                    for (int r = 3; r >= 0; r--) {                 // layered glow rings
                        float rad = 28.0f + r * 6.0f + wob;
                        unsigned char a = (unsigned char)(40 + r * 10 + charge * 80);
                        DrawCircle((int)cx, (int)cy, rad, {120, 80, 210, a});
                    }
                    DrawCircle((int)cx, (int)cy, 18.0f + wob * 0.5f, {180, 150, 255, 180});
                    DrawCircleLines((int)cx, (int)cy, 30.0f, {210, 190, 255, 220});
                    if (charge > 0.0f) {   // a brightening core as it pulls you in
                        DrawCircle((int)cx, (int)cy, 14.0f * charge + 4.0f,
                                   {235, 220, 255, (unsigned char)(220 * charge)});
                    }
                }

                for (const EnemyEntity& e : enemies) e.draw();
                if (boss.active) boss.draw();   // boss + its projectiles/shockwave

                // Hub NPCs: a robed figure (the vendor is gold-trimmed), the name
                // floating above, and a "talk" prompt when the player is in range.
                if (areaIndex(map) == 0) {
                    for (size_t n = 0; n < hubNPCs.size(); n++) {
                        const NPC& npc = hubNPCs[n];
                        Color robe = npc.isShop ? Color{180, 150, 70, 255} : Color{90, 110, 170, 255};
                        DrawRectangleRec(npc.rect(), robe);
                        DrawRectangleLinesEx(npc.rect(), 2.0f, {230, 225, 240, 220});
                        DrawCircle((int)(npc.pos.x + 15), (int)(npc.pos.y + 8), 8, {235, 220, 200, 255});
                        DrawText(npc.name,
                                 (int)(npc.pos.x + 15) - MeasureText(npc.name, 16)/2,
                                 (int)npc.pos.y - 22, 16, {235, 225, 250, 230});
                        if (atNPC == (int)n) {
                            const char* pr = npc.isShop ? "Up: Shop" : "Up: Talk";
                            DrawText(pr, (int)(npc.pos.x + 15) - MeasureText(pr, 16)/2,
                                     (int)npc.pos.y - 42, 16, {255, 230, 140, 255});
                        }
                    }
                }
                for (const Pickup& p : pickups) {
                    float yo = sinf(p.bob * 3.0f) * 4.0f;
                    Color c = !p.item ? Color{255, 255, 255, 255} :
                              p.item->getType() == ITEM_WEAPON ? Color{255, 150, 120, 255} :
                              p.item->getType() == ITEM_ARMOR  ? Color{150, 190, 255, 255} :
                                                                 Color{150, 255, 170, 255};
                    DrawCircle((int)p.position.x, (int)(p.position.y + yo), 9, c);
                    DrawCircleLines((int)p.position.x, (int)(p.position.y + yo), 12, {255, 255, 255, 130});
                }
                player.draw();

                // Focus channel: a ring tightening inward as the heal charges,
                // then a soft green burst the moment it completes.
                Vector2 pc = { player.position.x + player.width  * 0.5f,
                               player.position.y + player.height * 0.5f };
                if (focusTimer > 0.0f) {
                    float t = focusTimer / focusTime;             // 0..1
                    float r = 46.0f * (1.0f - t) + 18.0f;          // shrinks as it fills
                    DrawCircleLines((int)pc.x, (int)pc.y, r,        {150, 200, 255, 200});
                    DrawCircleLines((int)pc.x, (int)pc.y, r + 2.0f, {120, 170, 255, 120});
                }
                if (focusFlashTimer > 0.0f) {
                    float a = focusFlashTimer / 0.8f;
                    DrawCircle((int)pc.x, (int)pc.y, 40.0f * (1.0f - a) + 20.0f,
                               {120, 230, 160, (unsigned char)(120 * a)});
                    focusFlashTimer -= dt;
                }
            EndMode2D();

            drawHUD(player, worldTheme);

            // SOUL meter: charges on landed hits; hold F (grounded + still) to
            // channel a heal. A gold tick marks the cost threshold so it's clear
            // when there's enough to focus.
            {
                int sx = 20, sy = 118, sw = 120, sh = 12;
                DrawText("SOUL", sx, sy - 16, 14, {175, 200, 255, 255});
                DrawRectangle(sx, sy, sw, sh, {20, 25, 45, 255});
                int filled = (int)(sw * ((float)soul / (float)SOUL_MAX));
                DrawRectangle(sx, sy, filled, sh, {120, 180, 255, 255});
                int costX = sx + (int)(sw * ((float)FOCUS_COST / (float)SOUL_MAX));
                DrawRectangle(costX, sy - 2, 2, sh + 4, {255, 230, 120, 220});
                DrawRectangleLines(sx, sy, sw, sh, {90, 110, 160, 255});
            }

            // Wallet: a coin glyph + the running "Ash" total, with a brief gold
            // "+N" popup whenever a drop lands.
            {
                int wx = 24, wy = 146;
                DrawCircle(wx, wy + 8, 8, {230, 200, 90, 255});
                DrawCircleLines(wx, wy + 8, 8, {120, 95, 30, 255});
                DrawText(TextFormat("x %d", coins), wx + 16, wy, 18, {240, 220, 150, 255});
                if (coinFlashTimer > 0.0f) {
                    float a = coinFlashTimer / 1.2f;
                    DrawText(TextFormat("+%d", coinFlashAmt), wx + 84, wy, 16,
                             {255, 235, 140, (unsigned char)(255.0f * fminf(a, 1.0f))});
                    coinFlashTimer -= dt;
                }
            }

            // Boss HP bar: a wide bar across the top-center while the boss is alive,
            // with its name and a phase pip. Drawn in screen space (outside the
            // camera), under the other flashes.
            if (boss.active && boss.alive()) {
                const int barW = 720, barH = 22;
                const int barX = SCREEN_W / 2 - barW / 2;
                const int barY = 44;
                const char* bname = "The First Corruption";
                DrawText(bname, SCREEN_W / 2 - MeasureText(bname, 20) / 2, barY - 26, 20,
                         {235, 180, 255, 255});

                DrawRectangle(barX, barY, barW, barH, {25, 8, 20, 230});          // track
                int mh = boss.maxHP < 1 ? 1 : boss.maxHP;
                int filled = (int)(barW * ((float)boss.hp / mh));
                if (filled > 0) {
                    Color hpcol = (boss.phase == 2) ? Color{220, 60, 70, 255}
                                                    : Color{160, 60, 200, 255};
                    DrawRectangle(barX, barY, filled, barH, hpcol);
                }
                // 50% phase divider so the phase shift point is legible.
                DrawRectangle(barX + barW / 2, barY - 3, 2, barH + 6, {255, 230, 120, 220});
                DrawRectangleLinesEx({(float)barX, (float)barY, (float)barW, (float)barH},
                                     2.0f, {200, 160, 230, 255});
                // Phase pip.
                DrawText(TextFormat("Phase %d", boss.phase), barX + barW + 12, barY + 2, 18,
                         {235, 200, 255, 255});
            }

            // Boss defeated banner.
            if (bossVictoryFlashTimer > 0.0f) {
                float a = fminf(bossVictoryFlashTimer / 3.0f, 1.0f);
                const char* vtxt = "THE CORRUPTION RECEDES";
                DrawText(vtxt, SCREEN_W / 2 - MeasureText(vtxt, 34) / 2, SCREEN_H / 2 - 150, 34,
                         {255, 220, 130, (unsigned char)(255.0f * a)});
                bossVictoryFlashTimer -= dt;
            }

            // Parry success flash
            if (parryFlashTimer > 0.0f) {
                float alpha = parryFlashTimer / 0.7f;
                const char* ptxt = "PARRIED!";
                DrawText(ptxt, SCREEN_W/2 - MeasureText(ptxt, 28)/2, SCREEN_H/2 - 90, 28,
                         {160, 220, 255, (unsigned char)(255.0f * alpha)});
                parryFlashTimer -= dt;
            }

            // Checkpoint reached flash (mirrors the parry flash, gold tint)
            if (checkpointFlashTimer > 0.0f) {
                float a = checkpointFlashTimer / 1.2f;
                const char* ctxt = "Checkpoint reached";
                DrawText(ctxt, SCREEN_W/2 - MeasureText(ctxt, 26)/2, SCREEN_H/2 - 130, 26,
                         {255, 215, 110, (unsigned char)(255.0f * a)});
                checkpointFlashTimer -= dt;
            }

            // Ability-unlocked banner: a framed "NEW ABILITY: <name>" that fades
            // out, fired by unlockForArea when a story ability is first granted.
            if (abilityFlashTimer > 0.0f) {
                float a = fminf(1.0f, abilityFlashTimer / 0.6f);   // hold, then fade
                unsigned char al = (unsigned char)(255.0f * a);
                const char* top = "NEW ABILITY";
                int tw = MeasureText(abilityFlashName, 40);
                int bw = (tw > 220 ? tw : 220) + 60;
                DrawRectangle(SCREEN_W/2 - bw/2, SCREEN_H/2 - 96, bw, 96,
                              {18, 10, 30, (unsigned char)(200.0f * a)});
                DrawRectangleLines(SCREEN_W/2 - bw/2, SCREEN_H/2 - 96, bw, 96,
                                   {180, 140, 240, al});
                DrawText(top, SCREEN_W/2 - MeasureText(top, 18)/2, SCREEN_H/2 - 86, 18,
                         {170, 150, 200, al});
                DrawText(abilityFlashName, SCREEN_W/2 - tw/2, SCREEN_H/2 - 60, 40,
                         {245, 225, 255, al});
                abilityFlashTimer -= dt;
            }

            // Portal prompt + charge bar: shown while standing in a portal.
            if (atDoor && gameState == GameState::PLAYING) {
                const char* dtxt = "Entering portal...";
                int w = MeasureText(dtxt, 22);
                DrawRectangle(SCREEN_W/2 - w/2 - 14, SCREEN_H/2 + 88, w + 28, 48, {20, 12, 35, 200});
                DrawText(dtxt, SCREEN_W/2 - w/2, SCREEN_H/2 + 94, 22, {220, 195, 255, 255});
                float c = fminf(1.0f, portalTimer / PORTAL_DWELL);
                DrawRectangle(SCREEN_W/2 - w/2, SCREEN_H/2 + 122, (int)(w * c), 8, {190, 160, 255, 255});
                DrawRectangleLines(SCREEN_W/2 - w/2, SCREEN_H/2 + 122, w, 8, {120, 110, 160, 255});
            }

            const char* hint = controlsHint(controls);
            DrawText(hint, SCREEN_W/2 - MeasureText(hint, 15)/2, SCREEN_H - 28, 15, {80, 70, 100, 255});

            if (gameState == GameState::PAUSED)    drawPauseOverlay();
            if (gameState == GameState::INVENTORY) drawInventoryScreen(player);
            if (gameState == GameState::SETTINGS)  drawSettingsScreen(audio, fullscreen, settingsSel);
            if (gameState == GameState::CONTROLS)  drawControlsScreen(controls, controlsSel, controlsCol, awaitingBind);
            if (gameState == GameState::CHARMS)    drawCharmsScreen(charms, charmsSel);
            if (gameState == GameState::SHOP)      drawShopScreen(charms, shopSel, coins);
            if (gameState == GameState::MAP) {
                if (mapPage == 1) {
                    drawCodexScreen(codexSel);
                } else {
                    Vector2 pcM = { player.position.x + player.width  * 0.5f,
                                    player.position.y + player.height * 0.5f };
                    drawMapScreen(AREA_NAMES, AREA_COUNT, areaIndex(map), areaVisited, *map, pcM);
                }
            }
            if (gameState == GameState::DIALOGUE) {
                // A simple framed line at the bottom of the screen.
                int bh = 120;
                DrawRectangle(0, SCREEN_H - bh, SCREEN_W, bh, {10, 8, 20, 230});
                DrawRectangleLines(0, SCREEN_H - bh, SCREEN_W, bh, {120, 110, 160, 200});
                DrawText(dialogueName, 60, SCREEN_H - bh + 18, 24, {255, 225, 140, 255});
                DrawText(dialogueLine, 60, SCREEN_H - bh + 54, 22, {220, 215, 235, 255});
                DrawText("[ Enter / Up to close ]", SCREEN_W - 320, SCREEN_H - 36, 18, {150, 145, 170, 255});
            }

            if (gameState == GameState::GAME_OVER) {
                DrawRectangle(0, 0, SCREEN_W, SCREEN_H, {0, 0, 0, 160});
                const char* go = "GAME OVER";
                DrawText(go, SCREEN_W/2 - MeasureText(go, 72)/2, SCREEN_H/2 - 80, 72, {200, 60, 60, 255});
                if ((int)(gameTime * 2) % 2 == 0) {
                    const char* retry = "Press ENTER to Retry";
                    DrawText(retry, SCREEN_W/2 - MeasureText(retry, 24)/2, SCREEN_H/2 + 30, 24,
                             {160, 120, 120, 255});
                }
            }
        }

        EndTextureMode();

        // …then the virtual target is scaled to fill the real window, preserving
        // aspect ratio with letterbox/pillarbox bars. scale picks the limiting
        // axis so the 16:9 image never distorts; src height is negative because
        // render textures are stored y-flipped (OpenGL origin at bottom-left).
        BeginDrawing();
        ClearBackground(BLACK);
        {
            float winW  = (float)GetScreenWidth();
            float winH  = (float)GetScreenHeight();
            float scale = fminf(winW / SCREEN_W, winH / SCREEN_H);
            float dstW  = SCREEN_W * scale;
            float dstH  = SCREEN_H * scale;
            Rectangle src = {0.0f, 0.0f, (float)SCREEN_W, -(float)SCREEN_H};
            Rectangle dst = {(winW - dstW) * 0.5f, (winH - dstH) * 0.5f, dstW, dstH};
            DrawTexturePro(screenTarget.texture, src, dst, {0.0f, 0.0f}, 0.0f, WHITE);
        }
        EndDrawing();
    }

    UnloadRenderTexture(screenTarget);
    for (Pickup& p : pickups) delete p.item;   // free any drops still on the ground

    audio.shutdown();
    CloseWindow();
    return 0;
}
