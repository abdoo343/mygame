#pragma once
#include "raylib.h"

// What the player is physically doing right now
enum class PlayerAction {
    IDLE,
    RUNNING,
    JUMPING,
    FALLING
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
    float coyoteTime   = 0.12f;   // grace window after walking off edge
    float coyoteTimer  = 0.0f;
    float jumpBuffer   = 0.12f;   // buffer: jump queued just before landing
    float jumpBufTimer = 0.0f;

    // --- HP Masks (Hollow Knight style, 4 masks) ---
    int maxMasks     = 4;
    int currentMasks = 4;

    // --- Interface ---
    Rectangle getRect() const;
    void handleInput();
    void applyPhysics(float dt);
    void resolveCollision(const Rectangle& platform);
    void draw() const;
};
