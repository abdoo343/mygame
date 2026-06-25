#pragma once
#include "raylib.h"

struct Tilemap;  // forward declaration — full include lives in PlayerEntity.cpp

// What the player is physically doing right now
enum class PlayerAction {
    IDLE,
    RUNNING,
    JUMPING,
    FALLING,
    ATTACKING,
    PARRYING
};

// All real-time physics and rendering data for the player.
// RPG stats (HP, ATK, inventory) will live in the existing Player class
// and connect here in a later phase.
struct PlayerEntity {

    // --- Position & Physics ---
    Vector2 position  = {0.0f, 0.0f};
    Vector2 velocity  = {0.0f, 0.0f};

    float width      = 32.0f;
    float height     = 48.0f;

    float moveSpeed  = 320.0f;
    float jumpForce  = -1200.0f;
    float gravity    = 2400.0f;

    // --- State ---
    bool onGround    = false;
    bool facingRight = true;
    PlayerAction action = PlayerAction::IDLE;

    // --- Jump feel ---
    float coyoteTime   = 0.12f;
    float coyoteTimer  = 0.0f;
    float jumpBuffer   = 0.12f;
    float jumpBufTimer = 0.0f;

    // --- HP Masks (Hollow Knight style, 4 masks) ---
    int maxMasks     = 4;
    int currentMasks = 4;

    // --- Attack ---
    float attackDuration      = 0.20f;
    float attackTimer         = 0.0f;
    float attackCooldown      = 0.32f;   // snappier nail combo chaining (was 0.40)
    float attackCooldownTimer = 0.0f;
    bool  attackHitLanded     = false;

    // --- Parry ---
    float parryWindow         = 0.15f;
    float parryTimer          = 0.0f;
    float parryCooldown       = 0.55f;
    float parryCooldownTimer  = 0.0f;
    float hitFlashTimer       = 0.0f;

    bool isAttacking() const { return attackTimer > 0.0f; }
    bool isParrying()  const { return parryTimer  > 0.0f; }

    // --- Interface ---
    Rectangle getRect() const;
    Rectangle getAttackHitbox() const;
    bool receiveHit();
    void handleInput();
    void applyPhysics(float dt);
    void collideWithMap(float dt, const Tilemap& map);  // axis-separated tile collision
    void draw() const;
};
