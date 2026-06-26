#include "BossEntity.h"
#include "Tilemap.h"
#include <cmath>

// Horizontal out-of-bounds counts as a wall so the boss can't leave the arena
// sideways; vertical out-of-bounds stays open. (Same helper the other entities use.)
static bool blocks(const Tilemap& map, int tx, int ty) {
    if (tx < 0 || tx >= map.width) return true;
    return map.isSolid(tx, ty);
}

Rectangle BossEntity::lungeHitbox() const {
    // The charging mass: the body inset a little so it reads as a wedge of menace
    // rather than the whole bounding box.
    const float pad = 8.0f;
    return { position.x + pad, position.y + pad,
             width - pad * 2.0f, height - pad * 2.0f };
}

Rectangle BossEntity::shockRect() const {
    // A wave that has grown to shockHalfW on either side of its origin, riding the
    // ground band just above the floor it landed on.
    return { shockOriginX - shockHalfW, shockTopY - shockHeight,
             shockHalfW * 2.0f, shockHeight };
}

void BossEntity::receiveDamage(int dmg) {
    if (!alive()) return;
    // Phase-shift roar is a full invulnerability window — the boss shrugs off hits.
    if (state == BossState::PHASE_SHIFT) return;

    hp -= dmg;
    hitFlashTimer = 0.18f;
    if (hp <= 0) {
        hp           = 0;
        state        = BossState::DEAD;
        attack       = BossAttack::NONE;
        shockActive  = false;
        victoryTimer = 3.0f;          // drives the corpse fade in draw()
        projectiles.clear();
    }
}

void BossEntity::update(float dt, const Tilemap& map, Vector2 playerCenter) {
    if (hitFlashTimer  > 0.0f) hitFlashTimer  -= dt;
    if (decideCooldown > 0.0f) decideCooldown -= dt;

    // Falls + resolves against the map without walking (used by non-moving states).
    auto settle = [&]() {
        velocity.x  = 0.0f;
        velocity.y += gravity * dt;
        collideWithMap(dt, map);
    };

    // --- Shockwave: independent of the boss state, expands + fades on its own. ---
    // It keeps living through RECOVER so the player still has to clear the floor.
    if (shockActive) {
        shockLife -= dt;
        shockHalfW += shockSpeed * dt;
        if (shockLife <= 0.0f) { shockActive = false; shockHit = false; }
    }

    // --- Projectiles: move, age, and cull, regardless of boss state. ---
    for (BossProjectile& p : projectiles) {
        if (p.spent) continue;
        p.life -= dt;
        p.position.x += p.velocity.x * dt;
        p.position.y += p.velocity.y * dt;
        p.velocity.y += gravity * 0.35f * dt;   // a gentle arc, not a straight line
        if (p.life <= 0.0f) p.spent = true;
    }
    // Cull spent projectiles so the vector doesn't grow without bound.
    for (size_t i = 0; i < projectiles.size(); ) {
        if (projectiles[i].spent) projectiles.erase(projectiles.begin() + i);
        else i++;
    }

    if (state == BossState::DEAD) {
        if (victoryTimer > 0.0f) victoryTimer -= dt;
        settle();
        return;
    }

    // --- Phase shift: a hard invulnerable beat the moment HP crosses 50%. ---
    // Detected here (not in receiveDamage) so it can't fire mid-attack-resolution.
    if (phase == 1 && hp <= maxHP / 2) {
        phase          = 2;
        state          = BossState::PHASE_SHIFT;
        stateTimer     = phaseShiftTime;
        attack         = BossAttack::NONE;
        swingHit       = false;
        decideCooldown = 0.35f;
        // Phase 2 is meaner: tighter telegraphs/recovery and a faster approach.
        telegraphTime  = 0.42f;
        attackTime     = 0.42f;
        recoverTime    = 0.50f;
        idleTime       = 0.38f;
        walkSpeed      = 125.0f;
        lungeSpeed     = 860.0f;
        hitFlashTimer  = 0.30f;
    }

    Vector2 c   = { position.x + width * 0.5f, position.y + height * 0.5f };
    float   dx  = playerCenter.x - c.x;
    float   dy  = playerCenter.y - c.y;
    float   dist = sqrtf(dx * dx + dy * dy);

    // ── INTRO ──────────────────────────────────────────────────────────────────
    if (state == BossState::INTRO) {
        facingRight = dx > 0.0f;
        stateTimer -= dt;
        settle();
        if (stateTimer <= 0.0f) { state = BossState::IDLE; stateTimer = idleTime; }
        return;
    }

    // ── PHASE_SHIFT ──────────────────────────────────────────────────────────────
    if (state == BossState::PHASE_SHIFT) {
        facingRight = dx > 0.0f;
        stateTimer -= dt;
        settle();
        if (stateTimer <= 0.0f) { state = BossState::IDLE; stateTimer = idleTime; }
        return;
    }

    // ── TELEGRAPH ── readable wind-up; the boss holds still and flashes/scales. ──
    if (state == BossState::TELEGRAPH) {
        facingRight = dx > 0.0f;          // lock onto the player during the tell
        stateTimer -= dt;
        if (stateTimer <= 0.0f) {
            // Commit the chosen attack.
            state      = BossState::ATTACK;
            stateTimer = attackTime;
            swingHit   = false;
            if (attack == BossAttack::LUNGE) {
                attackDirX = facingRight ? 1.0f : -1.0f;
            } else if (attack == BossAttack::SLAM) {
                velocity.y = -900.0f;     // leap up; the crash + shockwave is on landing
            } else if (attack == BossAttack::VOLLEY) {
                // Spit three dark-magic bolts in a vertical spread toward the player.
                Vector2 muzzle = { c.x + (facingRight ? width * 0.4f : -width * 0.4f),
                                   position.y + height * 0.35f };
                float aimX = playerCenter.x - muzzle.x;
                float aimY = playerCenter.y - muzzle.y;
                float len  = sqrtf(aimX * aimX + aimY * aimY);
                if (len < 1.0f) len = 1.0f;
                float nx = aimX / len, ny = aimY / len;
                const float speed = 430.0f;
                const float spread[3] = { -0.28f, 0.0f, 0.28f };   // radians off-aim
                for (float a : spread) {
                    float ca = cosf(a), sa = sinf(a);
                    float rx = nx * ca - ny * sa;     // rotate the aim vector
                    float ry = nx * sa + ny * ca;
                    BossProjectile p;
                    p.position = muzzle;
                    p.velocity = { rx * speed, ry * speed };
                    p.life     = 2.2f;
                    projectiles.push_back(p);
                }
            }
        }
        settle();
        return;
    }

    // ── ATTACK ── the active, damaging window. ───────────────────────────────────
    if (state == BossState::ATTACK) {
        stateTimer -= dt;
        if (attack == BossAttack::LUNGE) {
            // Charge horizontally; the seam-inset resolver stops it dead at a wall.
            velocity.x = attackDirX * lungeSpeed;
            velocity.y += gravity * dt;
            collideWithMap(dt, map);
            if (velocity.x == 0.0f) stateTimer = fminf(stateTimer, 0.05f);  // hit a wall: bail early
            if (stateTimer <= 0.0f) { state = BossState::RECOVER; stateTimer = recoverTime; }
        } else if (attack == BossAttack::SLAM) {
            // The leap (~0.75s) outlasts attackTime, so SLAM must NOT time out
            // while airborne — it stays in ATTACK until the FIRST grounded frame,
            // which plants the expanding shockwave, then recovers. A long safety
            // cap covers the (arena-impossible) case of never landing.
            velocity.x = 0.0f;
            velocity.y += gravity * dt;
            bool wasAir = !onGround;
            collideWithMap(dt, map);
            if (wasAir && onGround) {
                shockActive  = true;
                shockHit     = false;
                shockLife    = shockMaxLife;
                shockHalfW   = width * 0.5f;          // starts under the boss
                shockOriginX = position.x + width * 0.5f;
                shockTopY    = position.y + height;   // the floor the body rests on
                state        = BossState::RECOVER;
                stateTimer   = recoverTime;
            } else if (stateTimer <= -1.5f) {
                state      = BossState::RECOVER;       // safety: somehow never landed
                stateTimer = recoverTime;
            }
        } else {
            settle();   // VOLLEY: bolts already in flight; the body just holds
            if (stateTimer <= 0.0f) { state = BossState::RECOVER; stateTimer = recoverTime; }
        }
        return;
    }

    // ── RECOVER ── committed lag; vulnerable, can't act. ─────────────────────────
    if (state == BossState::RECOVER) {
        facingRight = dx > 0.0f;
        stateTimer -= dt;
        settle();
        if (stateTimer <= 0.0f) {
            state          = BossState::IDLE;
            stateTimer     = idleTime;
            decideCooldown = fmaxf(decideCooldown, phase == 2 ? 0.35f : 0.70f);
        }
        return;
    }

    // ── IDLE ── a short breather, then decide: attack if ready, else chase. ──────
    if (state == BossState::IDLE) {
        facingRight = dx > 0.0f;
        stateTimer -= dt;
        settle();
        if (stateTimer <= 0.0f) state = BossState::CHASE;
        return;
    }

    // ── CHASE (default) ──────────────────────────────────────────────────────────
    // Either commit a telegraphed attack (when in range + ready) or walk toward the
    // player, turning at walls/ledges exactly like EnemyEntity.
    facingRight = dx > 0.0f;

    bool inSight = dist <= detectRange;
    if (inSight && decideCooldown <= 0.0f && onGround) {
        // Pick an attack by range. Phase 2 mixes in the projectile volley when the
        // player is keeping their distance (so zoning out the boss isn't free).
        BossAttack choice = BossAttack::NONE;
        if (phase == 2 && (dist > lungeRange * 0.6f || (rand() % 100) < 35)) {
            choice = BossAttack::VOLLEY;
        } else if (dist <= slamRange) {
            choice = BossAttack::SLAM;
        } else if (dist <= lungeRange) {
            choice = BossAttack::LUNGE;
        }
        if (choice != BossAttack::NONE) {
            attack         = choice;
            state          = BossState::TELEGRAPH;
            stateTimer     = telegraphTime;
            decideCooldown = phase == 2 ? 0.9f : 1.4f;
            settle();
            return;
        }
    }

    // Walk toward the player. Probe the tile ahead for a wall or a ledge so the big
    // body doesn't march into either (grounded-only, same as EnemyEntity).
    velocity.x = (facingRight ? 1.0f : -1.0f) * walkSpeed;

    auto blockedAhead = [&](bool right) -> bool {
        if (!onGround) return false;
        const float ts = map.tileSize;
        float aheadX = right ? position.x + width + 2.0f : position.x - 2.0f;
        int   ax  = (int)floorf(aheadX / ts);
        int   ay0 = (int)floorf((position.y + 4.0f)          / ts);
        int   ay1 = (int)floorf((position.y + height - 4.0f) / ts);
        for (int ty = ay0; ty <= ay1; ty++)
            if (blocks(map, ax, ty)) return true;        // wall ahead
        int groundRow = (int)floorf((position.y + height + 1.0f) / ts);
        return !blocks(map, ax, groundRow);              // ledge ahead
    };
    if (blockedAhead(facingRight)) velocity.x = 0.0f;    // hold at a wall/ledge edge

    velocity.y += gravity * dt;
    collideWithMap(dt, map);
}

// Axis-separated tile collision — copied VERBATIM from EnemyEntity::collideWithMap
// (which itself mirrors PlayerEntity), including both correctness guards:
//   * dt clamped and a fast move split into sub-steps no larger than half a tile,
//     so the high-speed lunge/fall can't tunnel through a thin tile.
//   * each axis sweep insets the *perpendicular* edges by SEAM_INSET so the big
//     body resting flush on a floor (or pressed to a wall) doesn't snag on the
//     seam of the very tile it is touching.
void BossEntity::collideWithMap(float dt, const Tilemap& map) {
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

void BossEntity::draw() const {
    // --- Projectiles (drawn for every state so trailing bolts still render) ---
    for (const BossProjectile& p : projectiles) {
        if (p.spent) continue;
        DrawCircleV(p.position, p.radius + 3.0f, {120, 30, 150, 110});   // glow
        DrawCircleV(p.position, p.radius,        {180, 60, 220, 255});
        DrawCircleLines((int)p.position.x, (int)p.position.y, p.radius, {235, 180, 255, 230});
    }

    // --- Shockwave: two expanding bands hugging the floor on either side. ---
    if (shockActive) {
        float t = shockLife / shockMaxLife;             // 1 -> 0 as it fades
        unsigned char a = (unsigned char)(180.0f * t);
        Rectangle sr = shockRect();
        DrawRectangleRec(sr, {150, 40, 90, a});
        DrawRectangleLinesEx(sr, 3.0f, {255, 90, 140, (unsigned char)(220.0f * t)});
    }

    // --- Dead: a fading corpse marker, no body. ---
    if (state == BossState::DEAD) {
        unsigned char a = (unsigned char)(200.0f * fmaxf(victoryTimer / 3.0f, 0.0f));
        DrawRectangleRec(rect(), {30, 10, 35, a});
        DrawText("...silence...", (int)position.x, (int)position.y - 24, 18,
                 {180, 120, 200, a});
        return;
    }

    bool telegraph = (state == BossState::TELEGRAPH);
    bool attacking = (state == BossState::ATTACK);
    bool shifting  = (state == BossState::PHASE_SHIFT);

    // A TELEGRAPH grows the body outward so the wind-up reads from across the arena.
    float grow = 0.0f;
    if (telegraph) {
        float prog = 1.0f - (stateTimer / telegraphTime);   // 0 -> 1 over the tell
        grow = 10.0f * prog;
    }
    Rectangle body = { position.x - grow, position.y - grow,
                       width + grow * 2.0f, height + grow * 2.0f };

    // Phase 2 reads hotter (more crimson, brighter edge).
    Color fill = (phase == 2) ? Color{70, 12, 28, 255} : Color{40, 15, 55, 255};
    Color edge = (phase == 2) ? Color{220, 70, 90, 255} : Color{150, 70, 200, 255};
    DrawRectangleRec(body, fill);
    DrawRectangleLinesEx(body, 3.0f, edge);

    // Two glowing eyes facing the player.
    float ey = position.y + height * 0.22f;
    float exA = facingRight ? position.x + width - 34.0f : position.x + 14.0f;
    float exB = facingRight ? position.x + width - 18.0f : position.x + 30.0f;
    Color eye = (phase == 2) ? Color{255, 120, 90, 255} : Color{200, 120, 255, 255};
    DrawRectangle((int)exA, (int)ey, 12, 10, eye);
    DrawRectangle((int)exB, (int)ey, 12, 10, eye);

    // TELEGRAPH: a growing red flash + the kind of attack annotated, so the player
    // can read the threat and dash/jump.
    if (telegraph) {
        float prog = 1.0f - (stateTimer / telegraphTime);
        DrawRectangleRec(body, {255, 50, 40, (unsigned char)(150.0f * prog)});
        const char* tag =
            attack == BossAttack::LUNGE  ? "!! CHARGE !!" :
            attack == BossAttack::SLAM   ? "!! SLAM !!"   :
            attack == BossAttack::VOLLEY ? "!! VOLLEY !!" : "!!";
        DrawText(tag, (int)(position.x + width * 0.5f) - MeasureText(tag, 18) / 2,
                 (int)position.y - 30, 18, {255, 120, 90, 255});
    }

    // ATTACK: paint the live damaging hitbox so contact is legible.
    if (attacking && attack == BossAttack::LUNGE) {
        Rectangle hb = lungeHitbox();
        DrawRectangleRec(hb, {255, 120, 60, 130});
        DrawRectangleLinesEx(hb, 2.0f, {255, 180, 110, 220});
    }

    // PHASE_SHIFT: a roaring white-purple pulse + a banner.
    if (shifting) {
        float prog = stateTimer / phaseShiftTime;   // 1 -> 0
        DrawRectangleRec(body, {200, 120, 255, (unsigned char)(150.0f * prog)});
        const char* roar = "THE CORRUPTION SWELLS";
        DrawText(roar, (int)(position.x + width * 0.5f) - MeasureText(roar, 18) / 2,
                 (int)position.y - 30, 18, {235, 180, 255, 255});
    }

    // Damage flash (white overlay, same idiom as the enemy).
    if (hitFlashTimer > 0.0f) {
        unsigned char fa = (unsigned char)(180.0f * (hitFlashTimer / 0.18f));
        DrawRectangleRec(body, {255, 255, 255, fa});
    }
}
