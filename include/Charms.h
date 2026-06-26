#pragma once

// ── Charms (Hollow-Knight-style progression) ─────────────────────────────────
// V2 drops leveling/XP; build-defining power instead comes from CHARMS. Each
// charm costs a number of *notches*; you have a fixed notch budget, so equipping
// is about trade-offs, not stacking everything. Charms are data-driven: the
// table below is placeholder content the designer can freely retune, and the
// effects are plain deltas the game applies at point-of-use (no leveling math).
//
// This header is pure data (no raylib, no colors.h) so it is safe to include
// anywhere. main owns a CharmLoadout, saves/loads it, and recomputes the
// aggregate CharmEffects whenever the equipped set changes.

struct CharmDef {
    const char* name;
    const char* desc;
    int   notch;            // notch cost to equip
    int   price;            // coin cost to buy (0 = owned from the start)

    // Effect deltas — only the relevant fields are non-default per charm.
    int   nailDamage;       // flat bonus to nail damage
    int   soulPerHit;       // extra SOUL gained per landed hit
    int   focusHealBonus;   // extra HP restored per Focus channel
    float moveSpeedMult;    // 1.0 = unchanged
    float attackCdMult;     // 1.0 = unchanged (lower = faster swings)
    float focusTimeMult;    // 1.0 = unchanged (lower = faster channel)
};

// The roster. {name, desc, notch, price, nailDmg, soul, focusHeal, moveMult, atkCdMult, focusTimeMult}
// The two price-0 charms are owned from the start; the rest are bought at the hub shop.
static const CharmDef CHARMS[] = {
    {"Sharpened Nail", "Your nail bites deeper. +8 nail damage.",        2, 0,   8, 0, 0, 1.00f, 1.00f, 1.00f},
    {"Soul Catcher",   "Draw more SOUL from each strike. +7 per hit.",   1, 0,   0, 7, 0, 1.00f, 1.00f, 1.00f},
    {"Quick Slash",    "Swing the nail noticeably faster.",              2, 60,  0, 0, 0, 1.00f, 0.70f, 1.00f},
    {"Sprintmaster",   "Carry more speed on foot. +15% move speed.",     1, 45,  0, 0, 0, 1.15f, 1.00f, 1.00f},
    {"Deep Focus",     "Focus heals more, and channels faster.",         3, 120, 0, 0, 12,1.00f, 1.00f, 0.70f},
    {"Steady Soul",    "Calmer focus and a little extra SOUL.",          2, 80,  0, 4, 0, 1.00f, 1.00f, 0.85f},
};
static constexpr int CHARM_COUNT = (int)(sizeof(CHARMS) / sizeof(CHARMS[0]));

// Aggregated effect of the equipped set (ints summed, floats multiplied).
struct CharmEffects {
    int   nailDamage     = 0;
    int   soulPerHit     = 0;
    int   focusHealBonus = 0;
    float moveSpeedMult  = 1.0f;
    float attackCdMult   = 1.0f;
    float focusTimeMult  = 1.0f;
};

// Which charms are owned (bought) and equipped, within a fixed notch budget.
struct CharmLoadout {
    static constexpr int NOTCH_MAX = 5;
    bool equipped[CHARM_COUNT] = { false };
    bool owned   [CHARM_COUNT] = { false };

    CharmLoadout() {
        // Price-0 charms are owned from the start; the rest must be bought.
        for (int i = 0; i < CHARM_COUNT; i++) owned[i] = (CHARMS[i].price == 0);
    }

    int notchesUsed() const {
        int n = 0;
        for (int i = 0; i < CHARM_COUNT; i++) if (equipped[i]) n += CHARMS[i].notch;
        return n;
    }
    // Can charm i be toggled on right now? Must be owned and within budget.
    // (Turning a charm OFF is always allowed.)
    bool canEquip(int i) const {
        if (i < 0 || i >= CHARM_COUNT) return false;
        if (equipped[i]) return true;   // turning off is always fine
        if (!owned[i])   return false;  // can't equip what you don't own
        return notchesUsed() + CHARMS[i].notch <= NOTCH_MAX;
    }
    void toggle(int i) {
        if (i < 0 || i >= CHARM_COUNT) return;
        if (equipped[i]) { equipped[i] = false; return; }
        if (canEquip(i)) equipped[i] = true;
    }

    CharmEffects effects() const {
        CharmEffects fx;
        for (int i = 0; i < CHARM_COUNT; i++) {
            if (!equipped[i]) continue;
            const CharmDef& c = CHARMS[i];
            fx.nailDamage     += c.nailDamage;
            fx.soulPerHit     += c.soulPerHit;
            fx.focusHealBonus += c.focusHealBonus;
            fx.moveSpeedMult  *= c.moveSpeedMult;
            fx.attackCdMult   *= c.attackCdMult;
            fx.focusTimeMult  *= c.focusTimeMult;
        }
        return fx;
    }
};
