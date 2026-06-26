#pragma once
#include "raylib.h"

// Central audio for the game: a fixed bank of short SFX plus two streamed
// ambient music loops (one per world theme). Self-contained and raylib-only
// (never pull in colors.h here — its names clash with raylib's RED/GREEN/BLUE).
//
// All assets are procedurally generated WAVs under assets/sfx/ — see
// tools/gen_sfx.py. If the audio device can't be opened (e.g. a headless box),
// init() leaves `ready` false and every call becomes a harmless no-op.

enum class Sfx {
    JUMP, ATTACK, PARRY, HURT, ENEMY_HIT, ENEMY_DIE, DASH, PICKUP,
    CHECKPOINT, DOOR, LEVELUP, BOSS_HIT, BOSS_DIE, FOCUS, UI_MOVE, UI_CONFIRM,
    COUNT
};

enum class MusicTrack { NONE, SURFACE, TRANSITION, CORRUPTED };

struct AudioManager {
    bool  ready = false;
    Sound sounds[(int)Sfx::COUNT] = {};
    Music musicSurface    = {};
    Music musicTransition = {};
    Music musicCorrupted  = {};
    MusicTrack current    = MusicTrack::NONE;

    // 0..1, applied per-play (SFX) and continuously (music). `muted` zeroes both
    // without losing the stored levels.
    float sfxVolume   = 0.8f;
    float musicVolume = 0.5f;
    bool  muted       = false;

    void init();                    // InitAudioDevice + load every asset
    void shutdown();                // unload + close device
    void play(Sfx s);               // fire a one-shot SFX
    void playMusic(MusicTrack t);   // switch the looping ambient track
    void update();                  // pump the active music stream (call each frame)
    void applyMusicVolume();        // re-apply after a volume/mute change
};
