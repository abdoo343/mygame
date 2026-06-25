#include "EnemyEntity.h"
#include "Tilemap.h"
#include <cmath>

// Horizontal out-of-bounds counts as a wall so the enemy can't leave the map
// sideways; vertical out-of-bounds stays open.
static bool blocks(const Tilemap& map, int tx, int ty) {
    if (tx < 0 || tx >= map.width) return true;
    return map.isSolid(tx, ty);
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
    hp -= dmg;
    hitFlashTimer = 0.18f;
    if (hp <= 0) {
        hp = 0;
        state = EnemyState::DEAD;
    }
}

void EnemyEntity::getStunned(float dur) {
    stunTimer     = dur;
    state         = EnemyState::STUNNED;
    windupTimer   = 0.0f;             // cancel any in-progress swing
    strikeTimer   = 0.0f;
    cooldownTimer = atkCooldown;
}

void EnemyEntity::update(float dt, const Tilemap& map, Vector2 playerCenter) {
    if (hitFlashTimer > 0.0f) hitFlashTimer -= dt;
    if (alertTimer    > 0.0f) alertTimer    -= dt;
    if (cooldownTimer > 0.0f) cooldownTimer -= dt;

    // States that don't walk still fall and resolve against the map.
    auto settle = [&]() {
        velocity.x  = 0.0f;
        velocity.y += gravity * dt;
        collideWithMap(dt, map);
    };

    if (!alive()) { settle(); return; }

    if (state == EnemyState::STUNNED) {
        stunTimer -= dt;
        settle();
        if (stunTimer <= 0.0f) state = EnemyState::PATROL;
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
            cooldownTimer = atkCooldown;
            state         = EnemyState::CHASE;   // re-evaluate next frame
        }
        settle();
        return;
    }

    // --- Sensing ---
    Vector2 c    = { position.x + width * 0.5f, position.y + height * 0.5f };
    float   dx   = playerCenter.x - c.x;
    float   dy   = playerCenter.y - c.y;
    float   dist = sqrtf(dx * dx + dy * dy);
    bool    canSee = (dist <= detectRange) && (fabsf(dy) <= height * 2.0f);

    if (state == EnemyState::PATROL && canSee) {
        state      = EnemyState::CHASE;
        alertTimer = 0.6f;
    } else if (state == EnemyState::CHASE && dist > loseRange) {
        state = EnemyState::PATROL;
    }

    // --- In attack range: swing if ready, otherwise hold and face the player ---
    if (state == EnemyState::CHASE && dist <= attackRange) {
        facingRight = dx > 0.0f;
        if (cooldownTimer <= 0.0f) {
            state       = EnemyState::WINDUP;
            windupTimer = windupTime;
        }
        settle();
        return;
    }

    // --- Walking (patrol or chase) ---
    float speed = (state == EnemyState::CHASE) ? chaseSpeed : patrolSpeed;
    if (state == EnemyState::CHASE) facingRight = dx > 0.0f;

    // Probe the tile ahead for a wall or a ledge so we don't march into either.
    bool wallAhead = false, ledgeAhead = false;
    {
        const float ts     = map.tileSize;
        float aheadX = facingRight ? position.x + width + 2.0f : position.x - 2.0f;
        int   ax     = (int)floorf(aheadX / ts);
        int   ay0    = (int)floorf((position.y + 4.0f)          / ts);
        int   ay1    = (int)floorf((position.y + height - 4.0f) / ts);
        for (int ty = ay0; ty <= ay1; ty++)
            if (blocks(map, ax, ty)) { wallAhead = true; break; }
        int groundRow = (int)floorf((position.y + height + 1.0f) / ts);
        if (!blocks(map, ax, groundRow)) ledgeAhead = true;
    }

    if (onGround && (wallAhead || ledgeAhead)) {
        if (state == EnemyState::PATROL) {
            facingRight = !facingRight;                       // turn around
            velocity.x  = (facingRight ? 1.0f : -1.0f) * speed;
        } else {
            velocity.x = 0.0f;   // chasing but blocked by a wall/ledge — can't follow
        }
    } else {
        velocity.x = (facingRight ? 1.0f : -1.0f) * speed;
    }

    velocity.y += gravity * dt;
    collideWithMap(dt, map);
}

// Axis-separated tile collision — same approach as PlayerEntity::collideWithMap.
void EnemyEntity::collideWithMap(float dt, const Tilemap& map) {
    const float ts = map.tileSize;
    onGround = false;

    // ---- Horizontal ----
    position.x += velocity.x * dt;
    {
        Rectangle pr = rect();
        int minTx = (int)floorf(pr.x / ts);
        int maxTx = (int)floorf((pr.x + pr.width)  / ts);
        int minTy = (int)floorf(pr.y / ts);
        int maxTy = (int)floorf((pr.y + pr.height) / ts);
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
    position.y += velocity.y * dt;
    {
        Rectangle pr = rect();
        int minTx = (int)floorf(pr.x / ts);
        int maxTx = (int)floorf((pr.x + pr.width)  / ts);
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

    // Ground probe: keep onGround stable when resting flush on a tile top.
    if (!onGround && velocity.y >= 0.0f) {
        int ty = (int)floorf((position.y + height + 1.0f) / ts);
        int x0 = (int)floorf((position.x + 2.0f)          / ts);
        int x1 = (int)floorf((position.x + width - 2.0f)  / ts);
        for (int tx = x0; tx <= x1; tx++)
            if (blocks(map, tx, ty)) { onGround = true; break; }
    }
}

void EnemyEntity::draw() const {
    if (!alive()) {
        DrawText("Defeated!", (int)position.x - 6, (int)position.y - 22, 15,
                 {200, 80, 80, 200});
        return;
    }

    bool stunned = (state == EnemyState::STUNNED);
    bool windup  = (state == EnemyState::WINDUP);
    bool chasing = (state == EnemyState::CHASE) || (state == EnemyState::STRIKE);

    Color body =
        stunned ? Color{190, 110, 210, 255} :
        chasing ? Color{205, 70,  55,  255} :
                  Color{150, 70,  70,  255};
    Color edge =
        stunned ? Color{230, 170, 255, 255} :
                  Color{220, 110, 90,  255};

    DrawRectangleRec(rect(), body);
    DrawRectangleLinesEx(rect(), 2.0f, edge);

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
    int filled = (int)(width * (float)hp / maxHP);
    if (filled > 0)
        DrawRectangle((int)position.x, (int)position.y - 12, filled, 7, {210, 50, 50, 255});
    DrawRectangleLinesEx({position.x, position.y - 12.0f, width, 7.0f}, 1.0f, {120, 40, 40, 255});

    // Alert "!" the moment it spots the player
    if (alertTimer > 0.0f)
        DrawText("!", (int)(position.x + width * 0.5f) - 3, (int)position.y - 34, 26,
                 {255, 230, 80, 255});

    if (stunned)
        DrawText("STUNNED", (int)position.x - 6, (int)position.y - 30, 12,
                 {230, 170, 255, 220});
}
