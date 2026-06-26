#pragma once

// ── Story-gated abilities ────────────────────────────────────────────────────
// Metroidvania progression: the player starts able to move, jump, attack, parry
// and Focus (the core heal), but the *traversal/combat* abilities below begin
// LOCKED and are granted later — by the story in the finished game, and by
// first-entering a new area in this prototype. Gating lives in
// PlayerEntity::handleInput, which reads a pointer to one of these owned by main
// (so progress can be saved/loaded). Locking jump itself would brick the start,
// so jump is intentionally NOT a flag here.
struct Abilities {
    bool dash     = false;   // the dodge dash (Shift)
    bool wallJump = false;   // cling + jump off walls
    bool pogo     = false;   // the Boko down-attack bounce

    // Grant one ability by index (matches the save order below). Returns true
    // only if it was previously locked, so callers can fire an "unlocked!" cue
    // exactly once. The story / area-entry hooks call this.
    bool unlock(int which) {
        bool* slot = (which == 0) ? &dash : (which == 1) ? &wallJump : &pogo;
        if (*slot) return false;
        *slot = true;
        return true;
    }
};
