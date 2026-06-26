#include "PlayerEntity.h"
#include "Tilemap.h"
#include "Player.h"   // RPG stats layer (composition target for `stats`)
#include <cmath>

Rectangle PlayerEntity::getRect() const {
    return {position.x, position.y, width, height};
}

// Is this story-gated ability unlocked? A null `abilities` (tests/tools) means
// "everything available" so non-game callers never get locked out.
bool PlayerEntity::can(int which) const {
    if (!abilities) return true;
    switch (which) {
        case 0:  return abilities->dash;
        case 1:  return abilities->wallJump;
        case 2:  return abilities->pogo;
        default: return true;
    }
}

Rectangle PlayerEntity::getAttackHitbox() const {
    // A down-attack reaches BELOW the feet (for the pogo); a normal swing reaches
    // out in the facing direction.
    if (downAttacking)
        return { position.x - 4.0f, position.y + height, width + 8.0f, 30.0f };
    float hbX = facingRight ? position.x + width : position.x - 42.0f;
    return {hbX, position.y + height * 0.25f, 42.0f, 22.0f};
}

// A connected down-attack bounces the player upward like a jump and refreshes
// the single air-dash, so pogos can be chained off enemies/spikes.
void PlayerEntity::pogoBounce() {
    velocity.y  = pogoForce;
    onGround    = false;
    airDashUsed = false;          // a pogo refreshes the air-dash
    coyoteTimer = 0.0f;
    action      = PlayerAction::JUMPING;
}

// A parry deflects the blow entirely (no damage). Otherwise the hit is routed
// through the RPG stats so armor mitigation and death are handled in one place.
bool PlayerEntity::receiveHit(int damage) {
    if (isParrying())      return true;              // parry deflects the blow entirely
    if (isDashing())       return false;             // dash i-frames: evade, no damage, no flash
    if (iframeTimer > 0.0f) return false;            // post-hit i-frames: still invulnerable, no damage
    if (stats) {
        // Equipped armor mitigates on top of the base armor that takeDamage
        // already applies. Clamp so a hit can never heal a heavily-armored player.
        int incoming = damage - stats->myGear.getBonusDefense();
        if (incoming < 0) incoming = 0;
        stats->takeDamage(incoming);
    }
    hitFlashTimer = 0.25f;
    iframeTimer   = iframeTime;                       // open the post-hit invulnerability window
    return false;
}

void PlayerEntity::handleInput(float dt, const InputMap& in) {
    // While a dash is live it commits: gravity is suspended (in applyPhysics),
    // velocity is forced along the locked direction, and all other input —
    // move, jump, attack, parry — is ignored until the dash expires.
    if (isDashing()) {
        velocity.x = dashDir * dashSpeed;
        velocity.y = 0.0f;
        return;
    }

    // Dash: Left-Shift or L. Off cooldown, not already dashing, and — in the air —
    // only ONCE per airtime (airDashUsed), so repeated air-dashes can't glide
    // across pits by zeroing fall speed each time. Locks to the current facing.
    if (can(0) && in.pressed(Action::Dash) &&
        dashCooldownTimer <= 0.0f && (onGround || !airDashUsed)) {
        dashTimer         = dashDuration;
        dashCooldownTimer = dashCooldown;
        dashDir           = facingRight ? 1.0f : -1.0f;
        velocity.x        = dashDir * dashSpeed;
        velocity.y        = 0.0f;
        action            = PlayerAction::DASHING;
        if (!onGround) airDashUsed = true;   // consume the single mid-air dash
        wallJumpLockTimer = 0.0f;            // a dash cancels any wall-jump lockout
        return;   // dash overrides every other action this frame
    }

    // Facing is locked while a swing is live so the hitbox can't whip around
    // mid-attack (you commit to the direction you started the nail in).
    bool canFlip = !isAttacking();

    bool pressLeft  = in.down(Action::Left);
    bool pressRight = in.down(Action::Right);

    // Pick a target speed from the input, then ease the current velocity toward
    // it (momentum) rather than snapping — this is what tones down the twitch.
    float targetVX = 0.0f;
    if (pressLeft && !pressRight) {
        targetVX = -moveSpeed;
        if (canFlip) facingRight = false;
    } else if (pressRight && !pressLeft) {
        targetVX = moveSpeed;
        if (canFlip) facingRight = true;
    }
    float ease = (onGround ? groundAccel : airAccel) * dt;
    if (ease > 1.0f) ease = 1.0f;
    velocity.x += (targetVX - velocity.x) * ease;
    if (targetVX == 0.0f && fabsf(velocity.x) < 6.0f) velocity.x = 0.0f;  // snap idle exact

    if (velocity.x != 0.0f && onGround && !isAttacking() && !isParrying())
        action = PlayerAction::RUNNING;
    if (velocity.x == 0.0f && onGround && !isAttacking() && !isParrying())
        action = PlayerAction::IDLE;

    // Wall cling decision (uses LAST frame's wall flags — 1-frame latency is
    // fine at 60 FPS). The player clings when airborne, not dashing, and holding
    // INTO a touched wall (A into a left wall, or D into a right wall). The cap
    // on fall speed itself lives in applyPhysics, which reads `wallSliding`.
    wallSliding = false;
    if (can(1) && !onGround && !isDashing()) {   // wall cling/jump must be unlocked
        if (pressLeft && touchingWallLeft) {
            wallSliding = true;
            wallDir     = -1;
            if (canFlip) facingRight = false;   // face the wall
        } else if (pressRight && touchingWallRight) {
            wallSliding = true;
            wallDir     = +1;
            if (canFlip) facingRight = true;    // face the wall
        }
    }
    if (wallSliding) {
        wallCoyoteTimer = wallCoyote;           // refill grace each clinging frame
        if (!isAttacking() && !isParrying())
            action = PlayerAction::WALL_SLIDING;
    }

    // Jump buffer
    if (in.pressed(Action::Jump))
        jumpBufTimer = jumpBuffer;

    // Wall jump takes priority over the ground/coyote jump: launching off a wall
    // requires being airborne with a live cling (or its coyote grace), which the
    // ground jump never is, so the two paths can't both fire and double-jump.
    bool canWallJump = !onGround && !isDashing() && (wallSliding || wallCoyoteTimer > 0.0f);
    bool canJump     = onGround || coyoteTimer > 0.0f;

    if (canWallJump && jumpBufTimer > 0.0f) {
        velocity.y       = wallJumpForceY;
        velocity.x       = -wallDir * wallJumpForceX;   // push away from the wall
        facingRight      = (wallDir < 0);               // face the launch direction
        jumpBufTimer     = 0.0f;
        wallSliding      = false;
        wallCoyoteTimer  = 0.0f;
        wallJumpLockTimer = wallJumpLock;               // hold off air control briefly
        if (!isAttacking() && !isParrying())
            action = PlayerAction::JUMPING;
    } else if (canJump && jumpBufTimer > 0.0f) {
        velocity.y   = jumpForce;
        onGround     = false;
        coyoteTimer  = 0.0f;
        jumpBufTimer = 0.0f;
        if (!isAttacking() && !isParrying())
            action = PlayerAction::JUMPING;
    }

    // During the wall-jump lockout, left/right input must NOT overwrite the
    // push-off horizontal velocity, or the arc would collapse instantly. Restore
    // the launch velocity that the move keys above clobbered this frame.
    if (wallJumpLockTimer > 0.0f)
        velocity.x = -wallDir * wallJumpForceX;

    bool jumpHeld = in.down(Action::Jump);
    if (!jumpHeld && velocity.y < -400.0f)
        velocity.y *= 0.80f;

    // Attack. Airborne + holding Down turns it into a downward pogo swing.
    if (in.pressed(Action::Attack) &&
        attackCooldownTimer <= 0.0f && !isParrying()) {
        attackTimer         = attackDuration;
        attackCooldownTimer = attackCooldown;
        attackHitLanded     = false;
        downAttacking       = can(2) && !onGround && in.down(Action::Down);
        action              = PlayerAction::ATTACKING;
    }

    // Parry
    if (in.pressed(Action::Parry) &&
        parryCooldownTimer <= 0.0f && !isAttacking()) {
        parryTimer         = parryWindow;
        parryCooldownTimer = parryCooldown;
        action             = PlayerAction::PARRYING;
    }
}

void PlayerEntity::applyPhysics(float dt) {
    // Coyote window (landing also refreshes the single air-dash)
    if (onGround) { coyoteTimer = coyoteTime; airDashUsed = false; }
    else          coyoteTimer -= dt;

    // Countdown all timers
    if (jumpBufTimer        > 0.0f) jumpBufTimer        -= dt;
    if (attackTimer         > 0.0f) attackTimer         -= dt;
    if (attackCooldownTimer > 0.0f) attackCooldownTimer -= dt;
    if (parryTimer          > 0.0f) parryTimer          -= dt;
    if (parryCooldownTimer  > 0.0f) parryCooldownTimer  -= dt;
    if (hitFlashTimer       > 0.0f) hitFlashTimer       -= dt;
    if (iframeTimer         > 0.0f) iframeTimer         -= dt;
    if (dashTimer           > 0.0f) dashTimer           -= dt;
    if (dashCooldownTimer   > 0.0f) dashCooldownTimer   -= dt;
    if (wallCoyoteTimer     > 0.0f) wallCoyoteTimer     -= dt;
    if (wallJumpLockTimer   > 0.0f) wallJumpLockTimer   -= dt;

    // Restore action when attack/parry/dash windows expire
    auto restoreAction = [this]() -> PlayerAction {
        return onGround
            ? (velocity.x != 0.0f ? PlayerAction::RUNNING : PlayerAction::IDLE)
            : PlayerAction::FALLING;
    };
    if (attackTimer <= 0.0f) downAttacking = false;   // down-swing ended -> normal nail
    if (attackTimer <= 0.0f && action == PlayerAction::ATTACKING) action = restoreAction();
    if (parryTimer  <= 0.0f && action == PlayerAction::PARRYING)  action = restoreAction();
    if (dashTimer   <= 0.0f && action == PlayerAction::DASHING)   action = restoreAction();
    // A cling that ended (let go, landed, or jumped off) falls back to fall/idle.
    if (!wallSliding && action == PlayerAction::WALL_SLIDING)     action = restoreAction();

    // Gravity is suspended for the whole dash so the burst stays flat and snappy.
    if (!onGround && !isDashing()) {
        // Heavier gravity on the way down makes the arc feel snappy and
        // intentional instead of floaty (a classic Hollow-Knight-style tweak).
        float g = (velocity.y > 0.0f) ? gravity * 1.35f : gravity;
        velocity.y += g * dt;
        if (velocity.y > 0.0f && action != PlayerAction::ATTACKING &&
            action != PlayerAction::PARRYING && action != PlayerAction::WALL_SLIDING)
            action = PlayerAction::FALLING;

        // Clinging to a wall: cap the descent so the player slides slowly down it
        // instead of free-falling (decision made in handleInput from input + flags).
        if (wallSliding && velocity.y > wallSlideSpeed)
            velocity.y = wallSlideSpeed;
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

    // Wall sensing for the cling/wall-jump system. Probe 1px outside each side
    // of the body across its vertical mid-span (a few samples between the top
    // and bottom edges) and flag whichever side touches a solid tile. These
    // flags are consumed next frame by handleInput/applyPhysics (1-frame
    // latency, imperceptible at 60 FPS). We sense only REAL solid tiles
    // (map.isSolid), NOT the out-of-bounds map edge — otherwise the level
    // boundary would be clingable and the player could wall-jump up it forever.
    touchingWallLeft  = false;
    touchingWallRight = false;
    {
        int leftTx  = (int)floorf((position.x - 1.0f)         / ts);
        int rightTx = (int)floorf((position.x + width + 1.0f) / ts);
        const float ys[3] = { position.y + 6.0f,
                              position.y + height * 0.5f,
                              position.y + height - 6.0f };
        for (float y : ys) {
            int ty = (int)floorf(y / ts);
            if (map.isSolid(leftTx,  ty)) touchingWallLeft  = true;
            if (map.isSolid(rightTx, ty)) touchingWallRight = true;
        }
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
    // Post-hit blink: while invulnerable, drop the body on alternating ~0.08s
    // beats so it flickers in and out. Skipped during a dash, which has its own
    // afterimage trail and shouldn't strobe on top of it.
    if (iframeTimer > 0.0f && !isDashing() && fmodf(iframeTimer, 0.16f) < 0.08f)
        return;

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
        if (downAttacking) {
            // A downward crescent under the feet for the pogo.
            float yb = position.y + height;
            DrawLineEx({position.x - 2.0f,        yb + 6.0f},
                       {position.x + width + 2.0f, yb + 6.0f}, 3.5f, {220, 235, 255, sa});
            DrawLineEx({position.x + width * 0.5f, yb},
                       {position.x + width * 0.5f, yb + 24.0f}, 3.0f, {180, 200, 255, sa});
        } else {
            float y1 = position.y + height * 0.20f;
            float y2 = position.y + height * 0.72f;
            float x1 = facingRight ? position.x + width        : position.x;
            float x2 = facingRight ? position.x + width + 38.0f : position.x - 38.0f;
            DrawLineEx({x1, y1},          {x2, y2},          3.5f, {220, 235, 255, sa});
            DrawLineEx({x1, y1 + 5.0f},   {x2, y2 - 5.0f},   2.0f, {180, 200, 255, (unsigned char)(sa / 2)});
        }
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

    // Wall-slide friction sparks: a couple of small dust flecks on the wall side,
    // animated by position so they flicker up the contact edge as we slide down.
    if (action == PlayerAction::WALL_SLIDING) {
        float wallX = (wallDir < 0) ? position.x : position.x + width;  // contact edge
        for (int i = 0; i < 3; i++) {
            // Stagger the flecks along the body and let position drive the wiggle
            // so they shimmer without needing a dedicated timer.
            float fy = position.y + 10.0f + (float)i * (height - 18.0f) / 2.0f;
            float wob = sinf((position.y + (float)i * 17.0f) * 0.25f) * 2.0f;
            DrawCircle((int)(wallX + wob), (int)fy, 2, {210, 220, 255, 150});
        }
        DrawLineEx({wallX, position.y + 8.0f}, {wallX, position.y + height - 8.0f},
                   2.0f, {180, 200, 255, 90});
    }

    // Damage flash
    if (hitFlashTimer > 0.0f) {
        unsigned char fa = (unsigned char)(160.0f * (hitFlashTimer / 0.25f));
        DrawRectangle((int)position.x, (int)position.y, (int)width, (int)height,
                      {220, 50, 50, fa});
    }
}
