#include "PlayerEntity.h"
#include "Tilemap.h"
#include "Player.h"   // RPG stats layer (composition target for `stats`)
#include <cmath>

Rectangle PlayerEntity::getRect() const {
    return {position.x, position.y, width, height};
}

Rectangle PlayerEntity::getAttackHitbox() const {
    float hbX = facingRight ? position.x + width : position.x - 42.0f;
    return {hbX, position.y + height * 0.25f, 42.0f, 22.0f};
}

// A parry deflects the blow entirely (no damage). Otherwise the hit is routed
// through the RPG stats so armor mitigation and death are handled in one place.
bool PlayerEntity::receiveHit(int damage) {
    if (isParrying()) return true;                   // parry deflects the blow entirely
    if (isDashing())  return false;                  // dash i-frames: evade, no damage, no flash
    if (stats) {
        // Equipped armor mitigates on top of the base armor that takeDamage
        // already applies. Clamp so a hit can never heal a heavily-armored player.
        int incoming = damage - stats->myGear.getBonusDefense();
        if (incoming < 0) incoming = 0;
        stats->takeDamage(incoming);
    }
    hitFlashTimer = 0.25f;
    return false;
}

void PlayerEntity::handleInput() {
    // While a dash is live it commits: gravity is suspended (in applyPhysics),
    // velocity is forced along the locked direction, and all other input —
    // move, jump, attack, parry — is ignored until the dash expires.
    if (isDashing()) {
        velocity.x = dashDir * dashSpeed;
        velocity.y = 0.0f;
        return;
    }

    velocity.x = 0.0f;

    // Dash: Left-Shift or L. Usable from ground or air, off cooldown, not
    // already dashing. Locks the burst to the current facing direction.
    if ((IsKeyPressed(KEY_LEFT_SHIFT) || IsKeyPressed(KEY_L)) &&
        dashCooldownTimer <= 0.0f) {
        dashTimer         = dashDuration;
        dashCooldownTimer = dashCooldown;
        dashDir           = facingRight ? 1.0f : -1.0f;
        velocity.x        = dashDir * dashSpeed;
        velocity.y        = 0.0f;
        action            = PlayerAction::DASHING;
        return;   // dash overrides every other action this frame
    }

    // Facing is locked while a swing is live so the hitbox can't whip around
    // mid-attack (you commit to the direction you started the nail in).
    bool canFlip = !isAttacking();

    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) {
        velocity.x  = -moveSpeed;
        if (canFlip) facingRight = false;
        if (onGround && !isAttacking() && !isParrying())
            action = PlayerAction::RUNNING;
    }
    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) {
        velocity.x  = moveSpeed;
        if (canFlip) facingRight = true;
        if (onGround && !isAttacking() && !isParrying())
            action = PlayerAction::RUNNING;
    }
    if (velocity.x == 0.0f && onGround && !isAttacking() && !isParrying())
        action = PlayerAction::IDLE;

    // Jump buffer
    if (IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP))
        jumpBufTimer = jumpBuffer;

    bool canJump = onGround || coyoteTimer > 0.0f;
    if (canJump && jumpBufTimer > 0.0f) {
        velocity.y   = jumpForce;
        onGround     = false;
        coyoteTimer  = 0.0f;
        jumpBufTimer = 0.0f;
        if (!isAttacking() && !isParrying())
            action = PlayerAction::JUMPING;
    }

    bool jumpHeld = IsKeyDown(KEY_SPACE) || IsKeyDown(KEY_W) || IsKeyDown(KEY_UP);
    if (!jumpHeld && velocity.y < -400.0f)
        velocity.y *= 0.80f;

    // Attack: Z or J
    if ((IsKeyPressed(KEY_Z) || IsKeyPressed(KEY_J)) &&
        attackCooldownTimer <= 0.0f && !isParrying()) {
        attackTimer         = attackDuration;
        attackCooldownTimer = attackCooldown;
        attackHitLanded     = false;
        action              = PlayerAction::ATTACKING;
    }

    // Parry: X or K
    if ((IsKeyPressed(KEY_X) || IsKeyPressed(KEY_K)) &&
        parryCooldownTimer <= 0.0f && !isAttacking()) {
        parryTimer         = parryWindow;
        parryCooldownTimer = parryCooldown;
        action             = PlayerAction::PARRYING;
    }
}

void PlayerEntity::applyPhysics(float dt) {
    // Coyote window
    if (onGround) coyoteTimer = coyoteTime;
    else          coyoteTimer -= dt;

    // Countdown all timers
    if (jumpBufTimer        > 0.0f) jumpBufTimer        -= dt;
    if (attackTimer         > 0.0f) attackTimer         -= dt;
    if (attackCooldownTimer > 0.0f) attackCooldownTimer -= dt;
    if (parryTimer          > 0.0f) parryTimer          -= dt;
    if (parryCooldownTimer  > 0.0f) parryCooldownTimer  -= dt;
    if (hitFlashTimer       > 0.0f) hitFlashTimer       -= dt;
    if (dashTimer           > 0.0f) dashTimer           -= dt;
    if (dashCooldownTimer   > 0.0f) dashCooldownTimer   -= dt;

    // Restore action when attack/parry/dash windows expire
    auto restoreAction = [this]() -> PlayerAction {
        return onGround
            ? (velocity.x != 0.0f ? PlayerAction::RUNNING : PlayerAction::IDLE)
            : PlayerAction::FALLING;
    };
    if (attackTimer <= 0.0f && action == PlayerAction::ATTACKING) action = restoreAction();
    if (parryTimer  <= 0.0f && action == PlayerAction::PARRYING)  action = restoreAction();
    if (dashTimer   <= 0.0f && action == PlayerAction::DASHING)   action = restoreAction();

    // Gravity is suspended for the whole dash so the burst stays flat and snappy.
    if (!onGround && !isDashing()) {
        // Heavier gravity on the way down makes the arc feel snappy and
        // intentional instead of floaty (a classic Hollow-Knight-style tweak).
        float g = (velocity.y > 0.0f) ? gravity * 1.35f : gravity;
        velocity.y += g * dt;
        if (velocity.y > 0.0f && action != PlayerAction::ATTACKING && action != PlayerAction::PARRYING)
            action = PlayerAction::FALLING;
    }
    // NOTE: position movement + onGround reset now happen in collideWithMap()
}

// Treat horizontal out-of-bounds as solid walls so the player can't leave the
// map sideways; vertical out-of-bounds stays open (pits handled later).
static bool blocks(const Tilemap& map, int tx, int ty) {
    if (tx < 0 || tx >= map.width) return true;
    return map.isSolid(tx, ty);
}

// Move along one axis, then push the player out of any solid tile it overlaps.
// Resolving X and Y separately avoids the "snag on tile seams" bug that a
// single combined min-overlap pass produces on flat tiled floors.
//
// Two correctness guards baked in:
//   * dt is clamped, and a fast move is split into sub-steps no larger than
//     half a tile, so a high-speed jump/fall can't tunnel through a thin
//     floor or ceiling between frames (only the post-move AABB is tested).
//   * each axis sweep insets the *perpendicular* edges by SEAM_INSET, so a
//     body resting flush on a floor (or pressed flat against a wall) doesn't
//     catch the side of the very tile it is touching and stick on the seam.
void PlayerEntity::collideWithMap(float dt, const Tilemap& map) {
    const float ts = map.tileSize;

    // A frame spike (alt-tab, breakpoint) leaves a huge dt; cap it so physics
    // stays sane instead of teleporting the player across the level.
    if (dt > 0.05f) dt = 0.05f;

    // Sub-step so no single move exceeds half a tile -> no tunneling.
    float maxStep = ts * 0.5f;
    float travel  = fmaxf(fabsf(velocity.x), fabsf(velocity.y)) * dt;
    int   steps   = (int)ceilf(travel / maxStep);
    if (steps < 1) steps = 1;
    float sdt = dt / (float)steps;

    onGround = false;
    const float SEAM_INSET = 2.0f;  // keep flush edges off neighbouring seams

    for (int s = 0; s < steps; s++) {
        // ---- Horizontal ----
        position.x += velocity.x * sdt;
        {
            Rectangle pr = getRect();
            int minTx = (int)floorf(pr.x / ts);
            int maxTx = (int)floorf((pr.x + pr.width)  / ts);
            int minTy = (int)floorf((pr.y + SEAM_INSET)              / ts);
            int maxTy = (int)floorf((pr.y + pr.height - SEAM_INSET)  / ts);
            for (int ty = minTy; ty <= maxTy; ty++)
                for (int tx = minTx; tx <= maxTx; tx++) {
                    if (!blocks(map, tx, ty)) continue;
                    Rectangle t = map.tileRect(tx, ty);
                    if (!CheckCollisionRecs(pr, t)) continue;
                    if      (velocity.x > 0.0f) position.x = t.x - width;
                    else if (velocity.x < 0.0f) position.x = t.x + t.width;
                    velocity.x = 0.0f;
                    pr = getRect();
                }
        }

        // ---- Vertical ----
        position.y += velocity.y * sdt;
        {
            Rectangle pr = getRect();
            int minTx = (int)floorf((pr.x + SEAM_INSET)             / ts);
            int maxTx = (int)floorf((pr.x + pr.width - SEAM_INSET)  / ts);
            int minTy = (int)floorf(pr.y / ts);
            int maxTy = (int)floorf((pr.y + pr.height) / ts);
            for (int ty = minTy; ty <= maxTy; ty++)
                for (int tx = minTx; tx <= maxTx; tx++) {
                    if (!blocks(map, tx, ty)) continue;
                    Rectangle t = map.tileRect(tx, ty);
                    if (!CheckCollisionRecs(pr, t)) continue;
                    if (velocity.y > 0.0f) {          // falling -> land on top
                        position.y = t.y - height;
                        velocity.y = 0.0f;
                        onGround   = true;
                        if (action == PlayerAction::FALLING || action == PlayerAction::JUMPING)
                            action = (velocity.x != 0.0f) ? PlayerAction::RUNNING : PlayerAction::IDLE;
                    } else if (velocity.y < 0.0f) {   // rising -> hit ceiling
                        position.y = t.y + t.height;
                        velocity.y = 0.0f;
                    }
                    pr = getRect();
                }
        }

        if (velocity.x == 0.0f && velocity.y == 0.0f) break;  // nothing left to move
    }

    // Ground probe: a player resting flush on a tile top does not "overlap" it
    // (touching edges don't count as a collision), so probe 1px below the feet
    // to keep onGround stable instead of flickering off every other frame.
    if (!onGround && velocity.y >= 0.0f) {
        int   ty = (int)floorf((position.y + height + 1.0f) / ts);
        int   x0 = (int)floorf((position.x + SEAM_INSET)         / ts);
        int   x1 = (int)floorf((position.x + width - SEAM_INSET) / ts);
        for (int tx = x0; tx <= x1; tx++)
            if (blocks(map, tx, ty)) { onGround = true; break; }
    }
}

// ── Visual constants ──────────────────────────────────────────────────────────
static const Color BODY_DARK   = {25,  20,  45,  255};
static const Color CLOAK_COLOR = {60,  50,  100, 230};
static const Color SOUL_GLOW   = {180, 200, 255, 180};
static const Color EYE_WHITE   = {240, 240, 255, 255};
static const Color EYE_PUPIL   = {10,  5,   25,  255};
static const Color BLADE_COLOR = {200, 210, 240, 220};

void PlayerEntity::draw() const {
    float cx = position.x + width / 2.0f;

    // Dash trail: a few translucent afterimages trailing behind the burst
    // direction, fading with distance — drawn first so the body sits on top.
    if (isDashing()) {
        const int GHOSTS = 4;
        for (int i = 1; i <= GHOSTS; i++) {
            float back = -dashDir * (float)i * 11.0f;            // offset opposite to motion
            unsigned char a = (unsigned char)(110.0f * (1.0f - (float)i / (GHOSTS + 1)));
            DrawRectangle((int)(position.x + back), (int)(position.y + 8),
                          (int)(width), (int)(height - 8), {120, 200, 255, a});
        }
        // Subtle motion streak across the body's mid-line
        float sx = position.x + (dashDir > 0.0f ? 0.0f : width);
        DrawLineEx({sx - dashDir * 44.0f, position.y + height * 0.5f},
                   {sx,                    position.y + height * 0.5f},
                   3.0f, {180, 220, 255, 150});
    }

    // Cloak
    DrawRectangle((int)(position.x - 3), (int)(position.y + 10),
                  (int)(width + 6),      (int)(height - 10), CLOAK_COLOR);

    // Body core
    DrawRectangle((int)(position.x + 5), (int)(position.y + 8),
                  (int)(width - 10),     (int)(height - 12), SOUL_GLOW);

    // Head
    DrawCircle((int)cx, (int)(position.y + 10), 10, BODY_DARK);
    DrawCircleLines((int)cx, (int)(position.y + 10), 10, CLOAK_COLOR);

    // Eye
    float eyeX = facingRight ? cx + 4.0f : cx - 4.0f;
    DrawCircle((int)eyeX, (int)(position.y + 10), 4, EYE_WHITE);
    DrawCircle((int)eyeX, (int)(position.y + 10), 2, EYE_PUPIL);

    // Static nail stub — hidden during active swing
    if (!isAttacking()) {
        if (facingRight)
            DrawRectangle((int)(position.x + width), (int)(position.y + height/2 - 2), 16, 3, BLADE_COLOR);
        else
            DrawRectangle((int)(position.x - 16),    (int)(position.y + height/2 - 2), 16, 3, BLADE_COLOR);
    }

    // Attack slash arc
    if (isAttacking()) {
        float t  = attackTimer / attackDuration;
        unsigned char sa = (unsigned char)(230.0f * t);
        Rectangle hb = getAttackHitbox();
        DrawRectangleRec(hb, {200, 220, 255, (unsigned char)(45.0f * t)});
        float y1 = position.y + height * 0.20f;
        float y2 = position.y + height * 0.72f;
        float x1 = facingRight ? position.x + width        : position.x;
        float x2 = facingRight ? position.x + width + 38.0f : position.x - 38.0f;
        DrawLineEx({x1, y1},          {x2, y2},          3.5f, {220, 235, 255, sa});
        DrawLineEx({x1, y1 + 5.0f},   {x2, y2 - 5.0f},   2.0f, {180, 200, 255, (unsigned char)(sa / 2)});
    }

    // Parry deflect ring
    if (isParrying()) {
        float t  = 1.0f - (parryTimer / parryWindow);
        float r  = 22.0f + t * 30.0f;
        unsigned char a = (unsigned char)(220.0f * (1.0f - t));
        DrawCircleLines((int)(position.x + width * 0.5f), (int)(position.y + height * 0.5f),
                        r, {160, 220, 255, a});
        DrawCircleLines((int)(position.x + width * 0.5f), (int)(position.y + height * 0.5f),
                        r * 0.65f, {160, 220, 255, (unsigned char)(a / 2)});
    }

    // Damage flash
    if (hitFlashTimer > 0.0f) {
        unsigned char fa = (unsigned char)(160.0f * (hitFlashTimer / 0.25f));
        DrawRectangle((int)position.x, (int)position.y, (int)width, (int)height,
                      {220, 50, 50, fa});
    }
}
