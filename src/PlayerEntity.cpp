#include "PlayerEntity.h"
#include <cmath>

Rectangle PlayerEntity::getRect() const {
    return {position.x, position.y, width, height};
}

void PlayerEntity::handleInput() {
    velocity.x = 0.0f;

    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) {
        velocity.x  = -moveSpeed;
        facingRight = false;
        if (onGround) action = PlayerAction::RUNNING;
    }
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) {
        velocity.x  = moveSpeed;
        facingRight = true;
        if (onGround) action = PlayerAction::RUNNING;
    }
    if (velocity.x == 0.0f && onGround)
        action = PlayerAction::IDLE;

    // Jump buffer: record intent even while airborne
    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP))
        jumpBufTimer = jumpBuffer;

    // Jump: honour buffer + coyote window
    bool canJump = onGround || coyoteTimer > 0.0f;
    if (canJump && jumpBufTimer > 0.0f) {
        velocity.y   = jumpForce;
        onGround     = false;
        coyoteTimer  = 0.0f;
        jumpBufTimer = 0.0f;
        action       = PlayerAction::JUMPING;
    }

    // Variable jump height: cut upward velocity when key released early
    bool jumpHeld = IsKeyDown(KEY_SPACE) || IsKeyDown(KEY_W) || IsKeyDown(KEY_UP);
    if (!jumpHeld && velocity.y < -400.0f)
        velocity.y *= 0.80f;
}

void PlayerEntity::applyPhysics(float dt) {
    // Coyote window: refresh while grounded, count down when airborne
    if (onGround) coyoteTimer = coyoteTime;
    else          coyoteTimer -= dt;

    // Jump buffer countdown
    if (jumpBufTimer > 0.0f) jumpBufTimer -= dt;

    if (!onGround) {
        velocity.y += gravity * dt;
        if (velocity.y > 0.0f)
            action = PlayerAction::FALLING;
    }

    position.x += velocity.x * dt;
    position.y += velocity.y * dt;

    // Reset each frame; resolveCollision sets back to true when landing
    onGround = false;
}

void PlayerEntity::resolveCollision(const Rectangle& plat) {
    Rectangle pr = getRect();
    if (!CheckCollisionRecs(pr, plat)) return;

    // Compute per-axis penetration depths
    float overlapTop   = (pr.y + pr.height) - plat.y;
    float overlapBot   = (plat.y + plat.height) - pr.y;
    float overlapLeft  = (pr.x + pr.width)  - plat.x;
    float overlapRight = (plat.x + plat.width) - pr.x;

    float minY = fminf(overlapTop, overlapBot);
    float minX = fminf(overlapLeft, overlapRight);

    // Resolve along the axis with the smallest penetration
    if (minY <= minX) {
        if (overlapTop < overlapBot) {
            // Player landing on top of platform
            position.y = plat.y - height;
            velocity.y = 0.0f;
            onGround   = true;
            if (action == PlayerAction::FALLING || action == PlayerAction::JUMPING)
                action = (velocity.x != 0.0f) ? PlayerAction::RUNNING : PlayerAction::IDLE;
        } else {
            // Player hit platform from below
            position.y = plat.y + plat.height;
            velocity.y = 0.0f;
        }
    } else {
        // Horizontal wall collision
        if (overlapLeft < overlapRight)
            position.x = plat.x - width;
        else
            position.x = plat.x + plat.width;
        velocity.x = 0.0f;
    }
}

// ── Visual constants ─────────────────────────────────────────────────────────
static const Color BODY_DARK   = {25,  20,  45,  255};
static const Color CLOAK_COLOR = {60,  50,  100, 230};
static const Color SOUL_GLOW   = {180, 200, 255, 180};
static const Color EYE_WHITE   = {240, 240, 255, 255};
static const Color EYE_PUPIL   = {10,  5,   25,  255};
static const Color BLADE_COLOR = {200, 210, 240, 220};

void PlayerEntity::draw() const {
    float cx = position.x + width / 2.0f;

    // Cloak (slightly wider than body for cape effect)
    DrawRectangle((int)(position.x - 3), (int)(position.y + 10),
                  (int)(width + 6),      (int)(height - 10), CLOAK_COLOR);

    // Body core with subtle soul glow
    DrawRectangle((int)(position.x + 5), (int)(position.y + 8),
                  (int)(width - 10),     (int)(height - 12), SOUL_GLOW);

    // Head
    DrawCircle((int)cx, (int)(position.y + 10), 10, BODY_DARK);
    DrawCircleLines((int)cx, (int)(position.y + 10), 10, CLOAK_COLOR);

    // Eye (single, facing direction)
    float eyeX = facingRight ? cx + 4.0f : cx - 4.0f;
    DrawCircle((int)eyeX, (int)(position.y + 10), 4, EYE_WHITE);
    DrawCircle((int)eyeX, (int)(position.y + 10), 2, EYE_PUPIL);

    // Nail / sword stub
    if (facingRight)
        DrawRectangle((int)(position.x + width), (int)(position.y + height/2 - 2), 16, 3, BLADE_COLOR);
    else
        DrawRectangle((int)(position.x - 16),    (int)(position.y + height/2 - 2), 16, 3, BLADE_COLOR);
}
