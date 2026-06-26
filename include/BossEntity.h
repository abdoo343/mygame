#pragma once
#include "raylib.h"
#include <vector>

// ── The First Corruption ───────────────────────────────────────────────────────
// The game's first boss: a large, telegraphed, two-phase fight in the spirit of
// Hollow Knight / Cuphead. Mirrors EnemyEntity's real-time style (position +
// velocity + gravity, the IDENTICAL sub-stepped seam-inset tile resolver) but is
// kept fully self-contained: plain-int HP, no RPG `Enemy` stats object, and only
// raylib.h pulled in (no colors.h, no item chain).
//
// State machine drives a readable, fair fight — every attack has a clear windup
// (color/scale change) the player can dash/jump away from:
//   INTRO       — a brief settle-in before it engages
//   IDLE        — sizing up the player between attacks (short pause)
//   CHASE       — walk toward the player, turning at walls/ledges like an enemy
//   TELEGRAPH   — rear back / raise up: the readable wind-up before an attack
//   ATTACK      — the active, damaging window (lunge dash / slam / volley)
//   RECOVER     — committed recovery lag after an attack
//   PHASE_SHIFT — invulnerable roar when crossing 50% HP into phase 2
//   DEAD        — defeated
struct Tilemap;  // forward declaration — full include lives in BossEntity.cpp

enum class BossState {
    INTRO,
    IDLE,
    CHASE,
    TELEGRAPH,
    ATTACK,
    RECOVER,
    PHASE_SHIFT,
    DEAD
};

// Which attack the boss committed to this swing (decided when TELEGRAPH starts).
enum class BossAttack {
    NONE,
    LUNGE,    // dash horizontally toward the player; body contact hurts
    SLAM,     // leap up then crash down; landing spawns an expanding shockwave
    VOLLEY    // (phase 2 only) spit a 3-projectile dark-magic spread
};

// A single dark-magic projectile lobbed during a VOLLEY. Lives inside the boss.
struct BossProjectile {
    Vector2 position = {0.0f, 0.0f};
    Vector2 velocity = {0.0f, 0.0f};
    float   life     = 0.0f;    // seconds remaining before it fizzles
    bool    spent    = false;   // marked dead once it hits the player or expires
    float   radius   = 9.0f;
    Rectangle rect() const {
        return { position.x - radius, position.y - radius, radius * 2.0f, radius * 2.0f };
    }
};

struct BossEntity {
    // --- Position & Physics (same shape as EnemyEntity) ---
    Vector2 position = {0.0f, 0.0f};
    Vector2 velocity = {0.0f, 0.0f};
    float   width    = 96.0f;
    float   height   = 120.0f;

    float walkSpeed  = 95.0f;     // CHASE approach speed
    float lungeSpeed = 760.0f;    // ATTACK dash speed (phase 1)
    float gravity    = 2400.0f;

    bool onGround    = false;
    bool facingRight = false;

    // --- Activation ---
    // A map either has a boss or it doesn't; an inactive boss is fully skipped by
    // main (no update/draw/collision). Set when spawned at a 'B' marker.
    bool active = false;

    // --- Health (plain ints — self-contained, no RPG stats object) ---
    int  maxHP = 400;
    int  hp    = 400;
    int  phase = 1;               // 1 (100%→50%) or 2 (<=50%, faster + volley)

    // --- Timers (drive the state machine like EnemyEntity's windup/strike/cd) ---
    float stateTimer    = 0.0f;   // counts down inside the timed states
    float decideCooldown = 0.0f;  // gap between attacks (shorter in phase 2)
    float hitFlashTimer = 0.0f;
    float victoryTimer  = 0.0f;   // set on death to drive a fade (main reads it too)

    // --- Tunable windows (phase 2 shortens the telegraph/recover) ---
    float telegraphTime = 0.55f;
    float attackTime    = 0.45f;
    float recoverTime    = 0.70f;
    float idleTime      = 0.55f;
    float introTime     = 1.10f;
    float phaseShiftTime = 1.10f; // invulnerable roar length

    // --- Senses / ranges ---
    float detectRange = 900.0f;   // it's a fixed arena fight, so this is generous
    float lungeRange  = 560.0f;   // close enough to commit a lunge
    float slamRange   = 260.0f;   // close enough to prefer a ground slam

    // --- Current attack bookkeeping ---
    BossState  state      = BossState::INTRO;
    BossAttack attack     = BossAttack::NONE;
    bool       swingHit   = false;   // per-attack guard: lunge/slam hits the player once
    float      attackDirX = 1.0f;    // lunge direction locked at attack start

    // --- Ground slam shockwave (an expanding damaging zone along the floor) ---
    bool  shockActive = false;
    float shockLife   = 0.0f;     // seconds remaining
    float shockMaxLife = 0.55f;
    float shockHalfW  = 0.0f;     // grows outward from shockOriginX each frame
    float shockSpeed  = 900.0f;   // px/s the leading edge travels
    float shockOriginX = 0.0f;    // floor x the slam landed on
    float shockTopY   = 0.0f;     // ground top the wave rides along
    float shockHeight = 46.0f;
    bool  shockHit    = false;    // one shockwave -> one tick of player damage

    // --- Projectiles (phase 2 volley) — owned in-place, no heap ---
    std::vector<BossProjectile> projectiles;

    // --- Damage the boss deals on a clean hit ---
    int contactDamage = 18;
    int slamDamage    = 24;
    int shockDamage   = 16;
    int projDamage    = 14;

    // --- Queries ---
    bool alive() const { return hp > 0; }
    Rectangle rect() const { return { position.x, position.y, width, height }; }

    // The body's damaging rect while a LUNGE is active (slightly inset so it reads
    // as "the charging mass", not a full-tile-wide hitbox). NONE/empty otherwise.
    Rectangle lungeHitbox() const;
    // The expanding shockwave's current damaging rect (only meaningful while active).
    Rectangle shockRect() const;

    bool isLungeActive() const {
        return state == BossState::ATTACK && attack == BossAttack::LUNGE;
    }
    // The falling body crushes on contact during a SLAM descent (before it lands
    // and spawns the shockwave). One hit per slam, guarded by swingHit in main.
    bool isSlamFalling() const {
        return state == BossState::ATTACK && attack == BossAttack::SLAM &&
               !onGround && velocity.y > 0.0f;
    }

    // --- Lifecycle ---
    void receiveDamage(int dmg);
    void update(float dt, const Tilemap& map, Vector2 playerCenter);
    void collideWithMap(float dt, const Tilemap& map);
    void draw() const;
};
