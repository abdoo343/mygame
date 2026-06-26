#include "AudioManager.h"

// File names line up index-for-index with the Sfx enum order.
static const char* SFX_FILES[(int)Sfx::COUNT] = {
    "assets/sfx/jump.wav",
    "assets/sfx/attack.wav",
    "assets/sfx/parry.wav",
    "assets/sfx/hurt.wav",
    "assets/sfx/enemy_hit.wav",
    "assets/sfx/enemy_die.wav",
    "assets/sfx/dash.wav",
    "assets/sfx/pickup.wav",
    "assets/sfx/checkpoint.wav",
    "assets/sfx/door.wav",
    "assets/sfx/levelup.wav",
    "assets/sfx/boss_hit.wav",
    "assets/sfx/boss_die.wav",
    "assets/sfx/focus.wav",
    "assets/sfx/ui_move.wav",
    "assets/sfx/ui_confirm.wav",
};

void AudioManager::init() {
    InitAudioDevice();
    if (!IsAudioDeviceReady()) {
        // No device (headless / no backend): stay silent but fully functional.
        ready = false;
        return;
    }
    ready = true;

    for (int i = 0; i < (int)Sfx::COUNT; i++)
        sounds[i] = LoadSound(SFX_FILES[i]);

    musicSurface    = LoadMusicStream("assets/sfx/music_surface.wav");
    musicTransition = LoadMusicStream("assets/sfx/music_transition.wav");
    musicCorrupted  = LoadMusicStream("assets/sfx/music_corrupted.wav");
    musicSurface.looping    = true;
    musicTransition.looping = true;
    musicCorrupted.looping  = true;
}

void AudioManager::shutdown() {
    if (!ready) return;
    for (int i = 0; i < (int)Sfx::COUNT; i++) UnloadSound(sounds[i]);
    UnloadMusicStream(musicSurface);
    UnloadMusicStream(musicTransition);
    UnloadMusicStream(musicCorrupted);
    CloseAudioDevice();
    ready = false;
}

void AudioManager::play(Sfx s) {
    if (!ready || muted) return;
    int i = (int)s;
    if (i < 0 || i >= (int)Sfx::COUNT) return;
    SetSoundVolume(sounds[i], sfxVolume);
    PlaySound(sounds[i]);
}

void AudioManager::applyMusicVolume() {
    if (!ready) return;
    float v = muted ? 0.0f : musicVolume;
    SetMusicVolume(musicSurface,    v);
    SetMusicVolume(musicTransition, v);
    SetMusicVolume(musicCorrupted,  v);
}

void AudioManager::playMusic(MusicTrack t) {
    if (!ready || t == current) return;

    // Stop whatever's playing, then start the requested track from the top.
    if (current == MusicTrack::SURFACE    && IsMusicStreamPlaying(musicSurface))    StopMusicStream(musicSurface);
    if (current == MusicTrack::TRANSITION && IsMusicStreamPlaying(musicTransition)) StopMusicStream(musicTransition);
    if (current == MusicTrack::CORRUPTED  && IsMusicStreamPlaying(musicCorrupted))  StopMusicStream(musicCorrupted);

    current = t;
    applyMusicVolume();
    if (t == MusicTrack::SURFACE)    PlayMusicStream(musicSurface);
    if (t == MusicTrack::TRANSITION) PlayMusicStream(musicTransition);
    if (t == MusicTrack::CORRUPTED)  PlayMusicStream(musicCorrupted);
}

void AudioManager::update() {
    if (!ready) return;
    if (current == MusicTrack::SURFACE)    UpdateMusicStream(musicSurface);
    if (current == MusicTrack::TRANSITION) UpdateMusicStream(musicTransition);
    if (current == MusicTrack::CORRUPTED)  UpdateMusicStream(musicCorrupted);
}
