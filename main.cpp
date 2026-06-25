#include "raylib.h"
#include "GameState.h"
#include "PlayerEntity.h"

#include <vector>
#include <cstdlib>
#include <ctime>
#include <cmath>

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

// ── Test level platforms ──────────────────────────────────────────────────────
// In a later phase these will be loaded from a tilemap.
// We define two sets to demo the WorldTheme switch.
static const std::vector<Rectangle> SURFACE_PLATFORMS = {
    {-200, 620, 1680, 80},   // wide ground
    {150,  490, 200,  20},
    {450,  400, 180,  20},
    {720,  470, 220,  20},
    {50,   330, 140,  20},
    {900,  350, 160,  20},
};

static const std::vector<Rectangle> CORRUPTED_PLATFORMS = {
    {-200, 620, 1680, 80},
    {100,  510, 160,  20},
    {360,  420, 140,  20},
    {600,  350, 180,  20},
    {820,  430, 200,  20},
    {200,  280, 120,  20},
    {700,  260, 120,  20},
};

// ── Drawing helpers ───────────────────────────────────────────────────────────

// Vertical gradient sky using horizontal strips
static void drawSky(Color top, Color bot) {
    for (int y = 0; y < SCREEN_H; y++) {
        float t = (float)y / SCREEN_H;
        Color c = {
            (unsigned char)(top.r + (bot.r - top.r) * t),
            (unsigned char)(top.g + (bot.g - top.g) * t),
            (unsigned char)(top.b + (bot.b - top.b) * t),
            255
        };
        DrawLine(0, y, SCREEN_W, y, c);
    }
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

static void drawPlatforms(const std::vector<Rectangle>& plats,
                          const ThemePalette& pal) {
    for (const Rectangle& p : plats) {
        DrawRectangleRec(p, pal.platformFill);
        DrawRectangleLinesEx(p, 2.0f, pal.platformEdge);
    }
}

// HP mask row at top-left
static void drawHUD(const PlayerEntity& player, WorldTheme theme) {
    for (int i = 0; i < player.maxMasks; i++) {
        bool full  = (i < player.currentMasks);
        Color fill = full ? (Color){200, 60, 60, 255} : (Color){50, 30, 30, 255};
        DrawCircle(32 + i * 38, 32, 14, fill);
        DrawCircleLines(32 + i * 38, 32, 14, WHITE);
    }

    // Theme label (debug / atmospheric)
    const char* label =
        (theme == WorldTheme::SURFACE)    ? "~ Surface ~"    :
        (theme == WorldTheme::TRANSITION) ? "~ Misty Hollow ~" :
                                            "~ Corrupted Depths ~";
    DrawText(label, SCREEN_W/2 - MeasureText(label, 18)/2, 12, 18,
             THEME_PALETTES[(int)theme].ambientText);
}

// ── Main menu ─────────────────────────────────────────────────────────────────
static void updateDrawMainMenu(GameState& state, bool& running, float time) {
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
        const char* start = "Press  ENTER  to Begin";
        DrawText(start, SCREEN_W/2 - MeasureText(start, 26)/2, 420, 26, YELLOW);
    }

    const char* quit = "ESC — Quit";
    DrawText(quit, SCREEN_W/2 - MeasureText(quit, 18)/2, 475, 18,
             {130, 120, 150, 255});

    // Controls hint
    DrawText("WASD / Arrow Keys — Move      SPACE — Jump      T — Toggle Theme (test)",
             20, SCREEN_H - 30, 15, {80, 70, 100, 255});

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
}

// ── Entry point ───────────────────────────────────────────────────────────────
int main() {
    srand((unsigned)time(nullptr));

    InitWindow(SCREEN_W, SCREEN_H, GAME_TITLE);
    SetTargetFPS(TARGET_FPS);

    // Game objects
    GameState  gameState  = GameState::MAIN_MENU;
    WorldTheme worldTheme = WorldTheme::SURFACE;
    bool running = true;

    PlayerEntity player;
    player.position = {220.0f, 530.0f};

    // Camera centered on player
    Camera2D cam = {};
    cam.zoom   = 1.0f;
    cam.offset = {SCREEN_W / 2.0f, SCREEN_H / 2.0f};

    float gameTime = 0.0f;

    // ── Game Loop ─────────────────────────────────────────────────────────────
    while (!WindowShouldClose() && running) {
        float dt = GetFrameTime();
        gameTime += dt;

        const std::vector<Rectangle>& platforms =
            (worldTheme == WorldTheme::SURFACE) ? SURFACE_PLATFORMS
                                                : CORRUPTED_PLATFORMS;
        const ThemePalette& pal = THEME_PALETTES[(int)worldTheme];

        // ── UPDATE ────────────────────────────────────────────────────────────
        if (gameState == GameState::PLAYING) {
            player.handleInput();
            player.applyPhysics(dt);

            for (const Rectangle& p : platforms)
                player.resolveCollision(p);

            // Camera smoothly tracks player center
            cam.target = {
                player.position.x + player.width  * 0.5f,
                player.position.y + player.height * 0.5f
            };

            // T key swaps theme (test / demo only, later tied to area transitions)
            if (IsKeyPressed(KEY_T)) {
                worldTheme = (worldTheme == WorldTheme::SURFACE)
                             ? WorldTheme::CORRUPTED
                             : WorldTheme::SURFACE;
                // Reset player to safe spawn when switching
                player.position  = {220.0f, 530.0f};
                player.velocity  = {0.0f, 0.0f};
                player.onGround  = false;
            }

            if (IsKeyPressed(KEY_ESCAPE)) gameState = GameState::PAUSED;
        }
        else if (gameState == GameState::PAUSED) {
            if (IsKeyPressed(KEY_ESCAPE)) gameState = GameState::PLAYING;
        }

        // ── DRAW ──────────────────────────────────────────────────────────────
        BeginDrawing();

        if (gameState == GameState::MAIN_MENU) {
            updateDrawMainMenu(gameState, running, gameTime);
        }
        else {
            // Sky background (drawn outside camera so it fills screen)
            drawSky(pal.skyTop, pal.skyBot);

            if (worldTheme == WorldTheme::CORRUPTED)
                drawCorruptionParticles(gameTime);

            BeginMode2D(cam);
                drawPlatforms(platforms, pal);
                player.draw();
            EndMode2D();

            drawHUD(player, worldTheme);
            DrawText("ESC Pause  |  T Switch Theme",
                     SCREEN_W - 260, SCREEN_H - 28, 15, {80, 70, 100, 255});

            if (gameState == GameState::PAUSED)
                drawPauseOverlay();
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
