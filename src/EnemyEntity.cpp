#include "EnemyEntity.h"
#include "Tilemap.h"
#include <cmath>

// Horizontal out-of-bounds counts as a wall so the enemy can't leave the map
// sideways; vertical out-of-bounds stays open.
static bool blocks(const Tilemap& map, int tx, int ty) {
    if (tx < 0 || tx >= map.width) return true;
    return map.isSolid(tx, ty);
}

// Is there a solid tile somewhere on the straight line between two pixels at the
// same row band? Used so the enemy never swings (or commits to a chase swing)
// through a wall it can't actually reach across.
static bool wallBetween(const Tilemap& map, float x0, float x1, float yTop, float yBot) {
    const float ts = map.tileSize;
    int txa = (int)floorf((x0 < x1 ? x0 : x1) / ts);
    int txb = (int)floorf((x0 < x1 ? x1 : x0) / ts);
    int ty0 = (int)floorf(yTop / ts);
    int ty1 = (int)floorf(yBot / ts);
    for (int tx = txa; tx <= txb; tx++)
        for (int ty = ty0; ty <= ty1; ty++)
            if (blocks(map, tx, ty)) return true;
    return false;
}

Rectangle EnemyEntity::rect() const {
    return {position.x, position.y, width, height};
}

// Melee reach box on the facing side, overlapping the body slightly.
Rectangle EnemyEntity::getAttackHitbox() const {
    const float reach = 40.0f;
    float x = facingRight ? position.x + width - 6.0f
                          : position.x - reach + 6.0f;
    return { x, position.y + 4.0f, reach, height - 8.0f };
}

void EnemyEntity::receiveDamage(int dmg) {
    if (!alive()) return;
    stats->takeDamage(dmg);          // armor mitigation handled in the RPG layer
    hitFlashTimer = 0.18f;
    if (!stats->checkAlive()) state = EnemyState::DEAD;
}

void EnemyEntity::getStunned(float dur) {
    stunTimer     = dur;
    state         = EnemyState::STUNNED;
    windupTimer   = 0.0f;             // cancel any in-progress swing
    strikeTimer   = 0.0f;
    cooldownTimer = atkCooldown;
}

// Build posture. Refreshes the regen grace so sustained pressure keeps it from
// draining. Returns true exactly when this push fills the meter (a break), but
// not while already staggered — you can't double-break.
bool EnemyEntity::addPosture(float amount) {
    if (!alive() || staggered) return false;
    posture += amount;
    postureGraceTimer = postureGraceTime;
    if (posture >= postureMax) {
        posture = postureMax;
        return true;
    }
    return false;
}

// Posture broke: enter the long, wide-open stagger (a stun flagged as a
// deathblow window). posture is held full for the duration, then reset on
// recovery in update().
void EnemyEntity::breakPosture() {
    staggered = true;
    posture   = postureMax;
    getStunned(staggerTime);
}

// The frontal guard is knocked down (by a deflect or a pogo). It stays down for
// the rest of the fight, and the break itself jolts the posture meter.
void EnemyEntity::breakShield() {
    if (!shielded) return;
    shielded      = false;
    hitFlashTimer = 0.22f;
    addPosture(30.0f);
}

// FLYER brain — a self-contained FSM that ignores gravity and tile collision
// (it floats over terrain). It steers to hover a little above the player and
// dives in to strike, reusing the shared WINDUP/STRIKE/STUNNED states. Called
// from update() after the shared timers have ticked.
void EnemyEntity::updateFlyer(float dt, const Tilemap& map, Vector2 playerCenter) {
    Vector2 c    = { position.x + width * 0.5f, position.y + height * 0.5f };
    float   dx   = playerCenter.x - c.x;
    float   dy   = playerCenter.y - c.y;
    float   dist = sqrtf(dx * dx + dy * dy);

    // Keep the body inside the map bounds after any move.
    auto clampToMap = [&]() {
        float maxX = map.pixelWidth()  - width;
        float maxY = map.pixelHeight() - height;
        if (position.x < 0.0f) position.x = 0.0f;
        if (position.y < 0.0f) position.y = 0.0f;
        if (position.x > maxX) position.x = maxX;
        if (position.y > maxY) position.y = maxY;
    };

    if (state == EnemyState::STUNNED) {
        stunTimer  -= dt;
        velocity.x *= 0.9f; velocity.y *= 0.9f;     // drift to a stop, no fall
        position.x += velocity.x * dt;
        position.y += velocity.y * dt;
        clampToMap();
        if (stunTimer <= 0.0f) {
            state = EnemyState::PATROL; staggered = false; posture = 0.0f; postureGraceTimer = 0.0f;
        }
        return;
    }
    if (state == EnemyState::WINDUP) {
        windupTimer -= dt;
        velocity.x *= 0.85f; velocity.y *= 0.85f;   // hold to telegraph
        position.x += velocity.x * dt; position.y += velocity.y * dt;
        if (windupTimer <= 0.0f) { state = EnemyState::STRIKE; strikeTimer = strikeTime; strikeLanded = false; }
        clampToMap();
        return;
    }
    if (state == EnemyState::STRIKE) {
        strikeTimer -= dt;
        // dive along the facing direction during the active window
        velocity.x = (facingRight ? 1.0f : -1.0f) * chaseSpeed * 1.4f;
        position.x += velocity.x * dt;
        if (strikeTimer <= 0.0f) {
            if (comboLeft > 0) { comboLeft--; state = EnemyState::WINDUP; windupTimer = windupTime * 0.55f; }
            else { cooldownTimer = atkCooldown; state = EnemyState::CHASE; }
        }
        clampToMap();
        return;
    }

    // PATROL / CHASE: acquire within detectRange (flyers see over walls), then
    // home toward a point a little above the player.
    if (state == EnemyState::PATROL && dist <= detectRange) { state = EnemyState::CHASE; alertTimer = 0.6f; }
    else if (state == EnemyState::CHASE && dist > loseRange) state = EnemyState::PATROL;

    facingRight = dx > 0.0f;

    if (state == EnemyState::CHASE && dist <= attackRange && cooldownTimer <= 0.0f) {
        state = EnemyState::WINDUP; windupTimer = windupTime;
        if (comboLeft <= 0) comboLeft = (GetRandomValue(0, 100) < 35) ? 1 : 0;
        return;
    }

    float spd = (state == EnemyState::CHASE) ? chaseSpeed : patrolSpeed;
    float tx  = playerCenter.x;
    float ty  = playerCenter.y - hoverOffset;
    float sx  = tx - c.x, sy = ty - c.y;
    float sl  = sqrtf(sx * sx + sy * sy);
    if (sl > 1.0f) { velocity.x = sx / sl * spd; velocity.y = sy / sl * spd; }
    else           { velocity.x = velocity.y = 0.0f; }
    position.x += velocity.x * dt;
    position.y += velocity.y * dt;
    clampToMap();
    (void)map;
}

void EnemyEntity::update(float dt, const Tilemap& map, Vector2 playerCenter) {
    if (hitFlashTimer > 0.0f) hitFlashTimer -= dt;
    if (alertTimer    > 0.0f) alertTimer    -= dt;
    if (cooldownTimer > 0.0f) cooldownTimer -= dt;

    // Posture recovery: after a grace period without fresh pressure, the meter
    // bleeds back down. Frozen while staggered (it stays pinned full there).
    if (postureGraceTimer > 0.0f) {
        postureGraceTimer -= dt;
    } else if (!staggered && posture > 0.0f) {
        posture -= postureRegen * dt;
        if (posture < 0.0f) posture = 0.0f;
    }

    // States that don't walk still fall and resolve against the map.
    auto settle = [&]() {
        velocity.x  = 0.0f;
        velocity.y += gravity * dt;
        collideWithMap(dt, map);
    };

    if (!alive()) { deadTimer += dt; settle(); return; }

    // A live deflect shove overrides state motion for its short window (the
    // state machine would overwrite velocity.x on its next tick otherwise).
    // Timers/states are frozen meanwhile — it reads as a brief reel backward.
    if (knockbackTimer > 0.0f) {
        knockbackTimer -= dt;
        velocity.x = knockbackVX;
        if (kind == EnemyKind::FLYER) {          // flyers ignore gravity/tiles
            position.x += velocity.x * dt;
            float maxX = map.pixelWidth() - width;
            if (position.x < 0.0f) position.x = 0.0f;
            if (position.x > maxX) position.x = maxX;
        } else {
            velocity.y += gravity * dt;
            collideWithMap(dt, map);
        }
        return;
    }

    // Flyers run an entirely separate, gravity-free brain.
    if (kind == EnemyKind::FLYER) { updateFlyer(dt, map, playerCenter); return; }

    if (state == EnemyState::STUNNED) {
        stunTimer -= dt;
        settle();
        if (stunTimer <= 0.0f) {
            state     = EnemyState::PATROL;
            staggered = false;        // recovered
            posture   = 0.0f;         // posture is spent after a stagger
            postureGraceTimer = 0.0f;
        }
        return;
    }

    if (state == EnemyState::WINDUP) {
        windupTimer -= dt;
        if (windupTimer <= 0.0f) {
            state        = EnemyState::STRIKE;
            strikeTimer  = strikeTime;
            strikeLanded = false;
        }
        settle();
        return;
    }

    if (state == EnemyState::STRIKE) {
        strikeTimer -= dt;
        if (strikeTimer <= 0.0f) {
            if (comboLeft > 0) {                 // chain a faster follow-up swing
                comboLeft--;
                state       = EnemyState::WINDUP;
                windupTimer = windupTime * 0.6f;
            } else {
                cooldownTimer = atkCooldown;
                state         = EnemyState::CHASE;   // re-evaluate next frame
            }
        }
        settle();
        return;
    }

    // --- Sensing ---
    Vector2 c    = { position.x + width * 0.5f, position.y + height * 0.5f };
    float   dx   = playerCenter.x - c.x;
    float   dy   = playerCenter.y - c.y;
    float   dist = sqrtf(dx * dx + dy * dy);
    // Line-of-sight: no spotting or chasing a player hidden behind a wall.
    bool    blocked = wallBetween(map, c.x, playerCenter.x, c.y - 4.0f, c.y + 4.0f);
    bool    canSee  = (dist <= detectRange) && (fabsf(dy) <= height * 2.0f) && !blocked;

    if (state == EnemyState::PATROL && canSee) {
        state      = EnemyState::CHASE;
        alertTimer = 0.6f;
    } else if (state == EnemyState::CHASE && (dist > loseRange || blocked)) {
        state = EnemyState::PATROL;
    }

    // --- In attack range: swing if ready, otherwise hold and face the player ---
    // Only commit when the player is on a reachable, level-ish band and there's no
    // wall in the swing path — otherwise the attack would whiff or hit through tile.
    bool strikeable = (fabsf(dy) <= height * 0.75f) && !blocked;
    if (state == EnemyState::CHASE && dist <= attackRange && strikeable) {
        facingRight = dx > 0.0f;
        if (cooldownTimer <= 0.0f) {
            state       = EnemyState::WINDUP;
            windupTimer = windupTime;
            // Open a combo: ARMORED always chains one follow-up; GROUND/HOPPER
            // sometimes do. comboLeft is only seeded at the start of a fresh combo.
            if (comboLeft <= 0)
                comboLeft = (kind == EnemyKind::ARMORED) ? 1
                          : (GetRandomValue(0, 100) < 40 ? 1 : 0);
        }
        settle();
        return;
    }

    // --- Walking (patrol or chase) ---
    float speed = (state == EnemyState::CHASE) ? chaseSpeed : patrolSpeed;
    if (state == EnemyState::CHASE) facingRight = dx > 0.0f;

    // HOPPER: while chasing on the ground, periodically leap toward the player to
    // close distance fast (Hollow-Knight husk). The leap arcs via normal gravity.
    if (kind == EnemyKind::HOPPER) {
        if (hopTimer > 0.0f) hopTimer -= dt;
        if (state == EnemyState::CHASE && onGround && hopTimer <= 0.0f) {
            velocity.y = -900.0f;
            velocity.x = (dx > 0.0f ? 1.0f : -1.0f) * chaseSpeed * 1.35f;
            hopTimer   = hopCooldown;
            onGround   = false;
            velocity.y += gravity * dt;
            collideWithMap(dt, map);
            return;   // committed to the leap arc this frame
        }
    }

    // Probe the tile ahead for a wall or a ledge so we don't march into either.
    // Only meaningful while grounded — an airborne enemy isn't about to walk off
    // anything, and an unconditional probe would false-trip mid-jump/knockback.
    auto blockedAhead = [&](bool right) -> bool {
        if (!onGround) return false;
        const float ts     = map.tileSize;
        float aheadX = right ? position.x + width + 2.0f : position.x - 2.0f;
        int   ax     = (int)floorf(aheadX / ts);
        int   ay0    = (int)floorf((position.y + 4.0f)          / ts);
        int   ay1    = (int)floorf((position.y + height - 4.0f) / ts);
        for (int ty = ay0; ty <= ay1; ty++)
            if (blocks(map, ax, ty)) return true;        // wall ahead
        int groundRow = (int)floorf((position.y + height + 1.0f) / ts);
        return !blocks(map, ax, groundRow);              // ledge ahead
    };

    if (blockedAhead(facingRight)) {
        if (state == EnemyState::PATROL && !blockedAhead(!facingRight)) {
            facingRight = !facingRight;                  // turn around (only if the way back is clear)
            velocity.x  = (facingRight ? 1.0f : -1.0f) * speed;
        } else {
            velocity.x = 0.0f;   // boxed in, or chasing but can't follow past a wall/ledge
        }
    } else {
        velocity.x = (facingRight ? 1.0f : -1.0f) * speed;
    }

    velocity.y += gravity * dt;
    collideWithMap(dt, map);
}

// Axis-separated tile collision — kept identical to PlayerEntity::collideWithMap
// on purpose, including the two correctness guards:
//   * dt is clamped and a fast move is split into sub-steps no larger than half
//     a tile, so a high-speed chase/fall can't tunnel through a thin tile.
//   * each axis sweep insets the *perpendicular* edges by SEAM_INSET so a body
//     resting flush on a floor (or pressed to a wall) doesn't snag on the seam
//     of the very tile it is touching — which otherwise hitches patrol walking.
void EnemyEntity::collideWithMap(float dt, const Tilemap& map) {
    const float ts = map.tileSize;

    if (dt > 0.05f) dt = 0.05f;

    float maxStep = ts * 0.5f;
    float travel  = fmaxf(fabsf(velocity.x), fabsf(velocity.y)) * dt;
    int   steps   = (int)ceilf(travel / maxStep);
    if (steps < 1) steps = 1;
    float sdt = dt / (float)steps;

    onGround = false;
    const float SEAM_INSET = 2.0f;

    for (int s = 0; s < steps; s++) {
        // ---- Horizontal ----
        position.x += velocity.x * sdt;
        {
            Rectangle pr = rect();
            int minTx = (int)floorf(pr.x / ts);
            int maxTx = (int)floorf((pr.x + pr.width)  / ts);
            int minTy = (int)floorf((pr.y + SEAM_INSET)             / ts);
            int maxTy = (int)floorf((pr.y + pr.height - SEAM_INSET) / ts);
            for (int ty = minTy; ty <= maxTy; ty++)
                for (int tx = minTx; tx <= maxTx; tx++) {
                    if (!blocks(map, tx, ty)) continue;
                    Rectangle t = map.tileRect(tx, ty);
                    if (!CheckCollisionRecs(pr, t)) continue;
                    if      (velocity.x > 0.0f) position.x = t.x - width;
                    else if (velocity.x < 0.0f) position.x = t.x + t.width;
                    velocity.x = 0.0f;
                    pr = rect();
                }
        }

        // ---- Vertical ----
        position.y += velocity.y * sdt;
        {
            Rectangle pr = rect();
            int minTx = (int)floorf((pr.x + SEAM_INSET)            / ts);
            int maxTx = (int)floorf((pr.x + pr.width - SEAM_INSET) / ts);
            int minTy = (int)floorf(pr.y / ts);
            int maxTy = (int)floorf((pr.y + pr.height) / ts);
            for (int ty = minTy; ty <= maxTy; ty++)
                for (int tx = minTx; tx <= maxTx; tx++) {
                    if (!blocks(map, tx, ty)) continue;
                    Rectangle t = map.tileRect(tx, ty);
                    if (!CheckCollisionRecs(pr, t)) continue;
                    if (velocity.y > 0.0f) {            // falling -> land on top
                        position.y = t.y - height;
                        velocity.y = 0.0f;
                        onGround   = true;
                    } else if (velocity.y < 0.0f) {     // rising -> hit ceiling
                        position.y = t.y + t.height;
                        velocity.y = 0.0f;
                    }
                    pr = rect();
                }
        }

        if (velocity.x == 0.0f && velocity.y == 0.0f) break;
    }

    // Ground probe: keep onGround stable when resting flush on a tile top.
    if (!onGround && velocity.y >= 0.0f) {
        int ty = (int)floorf((position.y + height + 1.0f) / ts);
        int x0 = (int)floorf((position.x + SEAM_INSET)         / ts);
        int x1 = (int)floorf((position.x + width - SEAM_INSET) / ts);
        for (int tx = x0; tx <= x1; tx++)
            if (blocks(map, tx, ty)) { onGround = true; break; }
    }
}

void EnemyEntity::draw() const {
    if (!alive()) {
        // Corpse marker fades out over a moment instead of floating forever.
        const float FADE = 1.6f;
        if (deadTimer >= FADE) return;
        unsigned char a = (unsigned char)(200.0f * (1.0f - deadTimer / FADE));
        DrawText("Defeated!", (int)position.x - 6, (int)position.y - 22, 15,
                 {200, 80, 80, a});
        return;
    }

    bool stunned = (state == EnemyState::STUNNED);
    bool windup  = (state == EnemyState::WINDUP);
    bool chasing = (state == EnemyState::CHASE) || (state == EnemyState::STRIKE);

    // Base colours per archetype so the roster reads at a glance, then the
    // staggered/stunned states override with their own tints.
    Color kindCalm, kindHot;
    switch (kind) {
        case EnemyKind::FLYER:   kindCalm = {70, 90, 160, 255};  kindHot = {90, 130, 230, 255};  break;
        case EnemyKind::HOPPER:  kindCalm = {70, 130, 80, 255};  kindHot = {90, 200, 110, 255};  break;
        case EnemyKind::ARMORED: kindCalm = {110, 115, 130, 255};kindHot = {150, 160, 180, 255}; break;
        default:                 kindCalm = {150, 70, 70, 255};  kindHot = {205, 70, 55, 255};   break;
    }
    Color body =
        staggered ? Color{245, 200, 90,  255} :
        stunned   ? Color{190, 110, 210, 255} :
        chasing   ? kindHot :
                    kindCalm;
    Color edge =
        staggered ? Color{255, 240, 170, 255} :
        stunned   ? Color{230, 170, 255, 255} :
                    Color{220, 110, 90,  255};

    DrawRectangleRec(rect(), body);
    DrawRectangleLinesEx(rect(), 2.0f, edge);

    // FLYER wings: two little triangles flapping at the sides.
    if (kind == EnemyKind::FLYER) {
        float wob = sinf((float)GetTime() * 14.0f) * 5.0f;
        Color wc = {180, 200, 255, 220};
        DrawTriangle({position.x, position.y + 10},
                     {position.x - 16, position.y + 4 + wob},
                     {position.x, position.y + 26}, wc);
        DrawTriangle({position.x + width, position.y + 10},
                     {position.x + width, position.y + 26},
                     {position.x + width + 16, position.y + 4 + wob}, wc);
    }

    // ARMORED shield: a steel plate on the facing side while the guard is up.
    if (shielded) {
        float sx = facingRight ? position.x + width - 2.0f : position.x - 6.0f;
        DrawRectangle((int)sx, (int)position.y + 4, 8, (int)height - 8, {205, 210, 225, 255});
        DrawRectangleLines((int)sx, (int)position.y + 4, 8, (int)height - 8, {120, 130, 150, 255});
    }

    // Eye facing the aim/move direction
    float ey = position.y + 14.0f;
    float ex = facingRight ? position.x + width - 14.0f : position.x + 6.0f;
    DrawRectangle((int)ex, (int)ey, 8, 6, {255, 230, 120, 255});

    // Windup telegraph: a growing red flash and an outline where the hit will land
    if (windup) {
        float t = 1.0f - (windupTimer / windupTime);
        DrawRectangleRec(rect(), {255, 60, 40, (unsigned char)(150.0f * t)});
        Rectangle hb = getAttackHitbox();
        DrawRectangleLinesEx(hb, 2.0f, {255, 120, 90, (unsigned char)(190.0f * t)});
    }

    // Strike: filled slash
    if (state == EnemyState::STRIKE) {
        Rectangle hb = getAttackHitbox();
        DrawRectangleRec(hb, {255, 180, 120, 170});
        DrawRectangleLinesEx(hb, 2.0f, {255, 220, 160, 220});
    }

    // Damage flash
    if (hitFlashTimer > 0.0f) {
        unsigned char fa = (unsigned char)(180.0f * (hitFlashTimer / 0.18f));
        DrawRectangleRec(rect(), {255, 255, 255, fa});
    }

    // HP bar
    DrawRectangle((int)position.x, (int)position.y - 12, (int)width, 7, {40, 15, 15, 255});
    int mhp = getMaxHP(); if (mhp < 1) mhp = 1;
    int filled = (int)(width * (float)getHP() / mhp);
    if (filled > 0)
        DrawRectangle((int)position.x, (int)position.y - 12, filled, 7, {210, 50, 50, 255});
    DrawRectangleLinesEx({position.x, position.y - 12.0f, width, 7.0f}, 1.0f, {120, 40, 40, 255});

    // Posture bar (just above the HP bar): a thin gold meter. Only shown once
    // some posture has built so resting enemies aren't cluttered. Pulses when full.
    if (posture > 0.5f) {
        DrawRectangle((int)position.x, (int)position.y - 20, (int)width, 5, {35, 28, 10, 255});
        int pf = (int)(width * (posture / postureMax));
        bool full = staggered || posture >= postureMax;
        Color pcol = full ? Color{255, 240, 150, 255} : Color{235, 185, 70, 255};
        if (pf > 0) DrawRectangle((int)position.x, (int)position.y - 20, pf, 5, pcol);
        DrawRectangleLinesEx({position.x, position.y - 20.0f, width, 5.0f}, 1.0f, {120, 95, 40, 255});
    }

    // Alert "!" the moment it spots the player
    if (alertTimer > 0.0f)
        DrawText("!", (int)(position.x + width * 0.5f) - 3, (int)position.y - 38, 26,
                 {255, 230, 80, 255});

    if (staggered)
        DrawText("STAGGERED", (int)position.x - 14, (int)position.y - 36, 14,
                 {255, 235, 150, 235});
    else if (stunned)
        DrawText("STUNNED", (int)position.x - 6, (int)position.y - 36, 12,
                 {230, 170, 255, 220});
}
