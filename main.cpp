#include "raylib.h"
#include "GameState.h"
#include "PlayerEntity.h"
#include "EnemyEntity.h"
#include "Tilemap.h"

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
    DrawText("WASD/Arrows Move  |  SPACE Jump  |  Z/J Attack  |  X/K Parry  |  T Theme",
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
    EnemyEntity  enemy;
    float parryFlashTimer = 0.0f;

    // Load levels (fall back to a flat default if a file is missing)
    Tilemap surfaceMap, corruptedMap;
    if (!surfaceMap.loadFromFile("assets/levels/surface.txt"))     surfaceMap.loadDefault();
    if (!corruptedMap.loadFromFile("assets/levels/corrupted.txt")) corruptedMap.loadDefault();
    Tilemap* map = &surfaceMap;

    // Place player + enemy at the active map's spawn markers
    auto spawnInto = [&](Tilemap* m) {
        player.position = m->playerSpawn;
        player.velocity = {0.0f, 0.0f};
        player.onGround = false;
        enemy = EnemyEntity();
        if (!m->enemySpawns.empty()) {
            enemy.position = { m->enemySpawns[0].x,
                               m->enemySpawns[0].y - enemy.height };  // rest on ground
        } else {
            enemy.hp = 0;                                             // no enemy here
        }
    };
    spawnInto(map);

    // Camera centered on player, clamped to level bounds
    Camera2D cam = {};
    cam.zoom   = 1.0f;
    cam.offset = {SCREEN_W / 2.0f, SCREEN_H / 2.0f};

    float gameTime = 0.0f;

    // ── Game Loop ─────────────────────────────────────────────────────────────
    while (!WindowShouldClose() && running) {
        float dt = GetFrameTime();
        gameTime += dt;

        const ThemePalette& pal = THEME_PALETTES[(int)worldTheme];

        // ── UPDATE ────────────────────────────────────────────────────────────
        if (gameState == GameState::PLAYING) {
            player.handleInput();
            player.applyPhysics(dt);
            player.collideWithMap(dt, *map);

            // Camera tracks player center, clamped so we never show past the map
            float halfW = SCREEN_W * 0.5f, halfH = SCREEN_H * 0.5f;
            float cx = player.position.x + player.width  * 0.5f;
            float cy = player.position.y + player.height * 0.5f;
            float maxX = fmaxf(halfW, map->pixelWidth()  - halfW);
            float maxY = fmaxf(halfH, map->pixelHeight() - halfH);
            cam.target = { fminf(fmaxf(cx, halfW), maxX),
                           fminf(fmaxf(cy, halfH), maxY) };

            // T key swaps theme + level
            if (IsKeyPressed(KEY_T)) {
                worldTheme = (worldTheme == WorldTheme::SURFACE)
                             ? WorldTheme::CORRUPTED
                             : WorldTheme::SURFACE;
                map = (worldTheme == WorldTheme::SURFACE) ? &surfaceMap : &corruptedMap;
                spawnInto(map);
            }

            // Enemy AI: patrol / chase / attack, with gravity + tile collision
            Vector2 playerCenter = { player.position.x + player.width  * 0.5f,
                                     player.position.y + player.height * 0.5f };
            enemy.update(dt, *map, playerCenter);

            if (enemy.alive()) {
                // Enemy strike hits the player (mirrors the player's own attack
                // resolution). The player can parry it during its swing.
                if (enemy.isStriking() && !enemy.strikeLanded &&
                    CheckCollisionRecs(enemy.getAttackHitbox(), player.getRect())) {
                    bool parried = player.receiveHit();
                    enemy.strikeLanded = true;
                    if (parried) {
                        enemy.getStunned(1.5f);
                        parryFlashTimer = 0.7f;
                    }
                }
                // Player nail hits the enemy — one hit per swing
                if (player.isAttacking() && !player.attackHitLanded &&
                    CheckCollisionRecs(player.getAttackHitbox(), enemy.rect())) {
                    enemy.receiveDamage(1);
                    player.attackHitLanded = true;
                }
            }

            // Game over
            if (player.currentMasks <= 0) gameState = GameState::GAME_OVER;

            if (IsKeyPressed(KEY_ESCAPE)) gameState = GameState::PAUSED;
        }
        else if (gameState == GameState::PAUSED) {
            if (IsKeyPressed(KEY_ESCAPE)) gameState = GameState::PLAYING;
        }
        else if (gameState == GameState::GAME_OVER) {
            if (IsKeyPressed(KEY_ENTER)) {
                player     = PlayerEntity();
                worldTheme = WorldTheme::SURFACE;
                map        = &surfaceMap;
                spawnInto(map);
                gameState  = GameState::PLAYING;
            }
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
                map->draw(pal.platformFill, pal.platformEdge, cam.target, SCREEN_W, SCREEN_H);
                enemy.draw();
                player.draw();
            EndMode2D();

            drawHUD(player, worldTheme);

            // Parry success flash
            if (parryFlashTimer > 0.0f) {
                float alpha = parryFlashTimer / 0.7f;
                const char* ptxt = "PARRIED!";
                DrawText(ptxt, SCREEN_W/2 - MeasureText(ptxt, 28)/2, SCREEN_H/2 - 90, 28,
                         {160, 220, 255, (unsigned char)(255.0f * alpha)});
                parryFlashTimer -= dt;
            }

            DrawText("Z/J Attack  |  X/K Parry  |  T Theme  |  ESC Pause",
                     SCREEN_W/2 - MeasureText("Z/J Attack  |  X/K Parry  |  T Theme  |  ESC Pause", 15)/2,
                     SCREEN_H - 28, 15, {80, 70, 100, 255});

            if (gameState == GameState::PAUSED)
                drawPauseOverlay();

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

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
