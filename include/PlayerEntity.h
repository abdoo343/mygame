#pragma once
#include "raylib.h"
#include "InputMap.h"    // Action-based controls (rebindable, raylib-only — safe here)
#include "Abilities.h"   // story-gated dash/wall-jump/pogo flags (header-only)

struct Tilemap;  // forward declaration — full include lives in PlayerEntity.cpp
class  Player;   // RPG stats layer — included only in the .cpp / main, to keep
                 // the colors.h-tainted item chain out of this header

// What the player is physically doing right now
enum class PlayerAction {
    IDLE,
    RUNNING,
    JUMPING,
    FALLING,
    ATTACKING,
    PARRYING,
    DASHING,
    WALL_SLIDING
};

// All real-time physics and rendering data for the player.
// RPG stats (HP, ATK, inventory, XP) live in the Player class and connect here
// via the non-owning `stats` pointer below (composition, set up by main).
struct PlayerEntity {

    // --- Position & Physics ---
    Vector2 position  = {0.0f, 0.0f};
    Vector2 velocity  = {0.0f, 0.0f};

    float width      = 32.0f;
    float height     = 48.0f;

    float moveSpeed  = 285.0f;     // calmer top speed (was 320)
    float jumpForce  = -1050.0f;   // weaker jump (was -1200) — less floaty/over-powered
    float gravity    = 2400.0f;

    // Momentum: horizontal velocity eases toward the input target instead of
    // snapping, so movement reads less twitchy. Air control is looser than
    // ground so mid-air adjustments still feel responsive. Higher = snappier.
    float groundAccel = 18.0f;
    float airAccel    = 11.0f;

    // --- State ---
    bool onGround    = false;
    bool facingRight = true;
    PlayerAction action = PlayerAction::IDLE;

    // --- Jump feel ---
    float coyoteTime   = 0.12f;
    float coyoteTimer  = 0.0f;
    float jumpBuffer   = 0.12f;
    float jumpBufTimer = 0.0f;

    // --- RPG stats (composition) ---
    // Non-owning: main owns the Player (unique_ptr) and points this at it.
    // HP, attack power, inventory, XP and leveling all live there now.
    Player* stats = nullptr;

    // --- Story-gated abilities (composition) ---
    // Non-owning: main owns the Abilities (so they save/load) and points here.
    // handleInput consults these so a locked dash/wall-jump/pogo simply can't
    // fire. If unset (nullptr) everything is treated as unlocked, so headless
    // tests and tools don't have to wire it up.
    const Abilities* abilities = nullptr;
    bool can(int which) const;   // dash=0, wallJump=1, pogo=2 — true if unlocked

    // --- Attack ---
    float attackDuration      = 0.20f;
    float attackTimer         = 0.0f;
    float attackCooldown      = 0.32f;   // snappier nail combo chaining (was 0.40)
    float attackCooldownTimer = 0.0f;
    bool  attackHitLanded     = false;

    // --- Down-attack / pogo ("Boko") ---
    // Attacking while airborne + holding Down swings the nail DOWNWARD. If that
    // hitbox connects with an enemy, the boss, or spikes, the player bounces back
    // up like a jump (and the air-dash refreshes) — Hollow-Knight style, lets you
    // chain off foes and clear spike pits from above.
    bool  downAttacking = false;     // true during a downward swing
    float pogoForce     = -820.0f;   // upward bounce velocity on a connected pogo
    bool  isDownAttacking() const { return isAttacking() && downAttacking; }
    void  pogoBounce();              // launch up + refresh the air-dash

    // --- Parry ---
    float parryWindow         = 0.15f;
    float parryTimer          = 0.0f;
    float parryCooldown       = 0.55f;
    float parryCooldownTimer  = 0.0f;
    float hitFlashTimer       = 0.0f;

    // --- Post-hit invulnerability (i-frames) ---
    // A landed hit grants a brief window of invulnerability so a single touch
    // can't drain several masks in consecutive frames; the body blinks while it
    // lasts. Distinct from the dash evade (full no-damage) — here damage already
    // applied, this just guards the follow-up frames.
    float iframeTime  = 0.7f;
    float iframeTimer = 0.0f;

    // --- Dash ---
    // A flat, snappy horizontal burst in the facing direction. Commits fully:
    // it suspends gravity, overrides move/jump/attack/parry, and grants i-frames
    // for its whole duration (an evade, not a deflect like parry).
    float dashSpeed         = 720.0f;
    float dashDuration      = 0.18f;
    float dashCooldown      = 0.45f;
    float dashTimer         = 0.0f;
    float dashCooldownTimer = 0.0f;
    float dashDir           = 1.0f;   // locked at dash start (+1 right, -1 left)
    bool  airDashUsed       = false;  // one air-dash per airtime; reset on landing

    // --- Wall cling + wall jump (Hollow-Knight style) ---
    // Sensing: collideWithMap probes either side of the body each frame and sets
    // touchingWallLeft/Right; handleInput/applyPhysics read last frame's flags
    // (1-frame latency, which is imperceptible at 60 FPS). When airborne and
    // holding into a touched wall, the player clings and slides slowly; a jump
    // then launches off the wall in the opposite direction with a brief input
    // lockout so the push-off arc reads instead of being cancelled by air control.
    bool  touchingWallLeft  = false;
    bool  touchingWallRight = false;
    bool  wallSliding       = false;   // decided in handleInput from input + wall flags
    int   wallDir           = 0;       // wall side while sliding: -1 left, +1 right

    float wallSlideSpeed    = 110.0f;     // capped descent speed while clinging
    float wallJumpForceY    = -1050.0f;   // upward launch off a wall
    float wallJumpForceX    = 380.0f;     // sideways push away from the wall
    float wallCoyote        = 0.10f;      // grace to still wall-jump just after letting go
    float wallCoyoteTimer   = 0.0f;
    float wallJumpLock      = 0.18f;      // lockout: input can't overwrite velocity.x
    float wallJumpLockTimer = 0.0f;

    bool isAttacking() const { return attackTimer > 0.0f; }
    bool isParrying()  const { return parryTimer  > 0.0f; }
    bool isDashing()   const { return dashTimer   > 0.0f; }

    // True whenever an incoming hit would be deflected or evaded entirely:
    // active parry, mid-dash, or still inside the post-hit i-frame window.
    bool isInvulnerable() const { return iframeTimer > 0.0f || isDashing() || isParrying(); }

    // --- Interface ---
    Rectangle getRect() const;
    Rectangle getAttackHitbox() const;
    bool receiveHit(int damage);   // routes damage through Player::takeDamage (armor); parry deflects
    void handleInput(float dt, const InputMap& in);  // dt: momentum easing; in: rebindable controls
    void applyPhysics(float dt);
    void collideWithMap(float dt, const Tilemap& map);  // axis-separated tile collision
    void draw() const;
};
