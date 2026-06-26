#!/usr/bin/env python3
"""Procedurally synthesize all of Ashen Depths' sound effects + ambient music.

No external assets and no third-party libraries — just the standard library.
Run from the repo root:  python3 tools/gen_sfx.py
Writes 16-bit mono PCM WAVs into assets/sfx/. Re-running is deterministic.

The palette is deliberately lo-fi / chiptune-ish: short square+noise SFX and two
soft drone loops (warm Surface, dark Corrupted). Kept conservative on amplitude
so nothing clips or stabs the ear through headphones.
"""
import math, os, struct, wave, random

SR = 22050  # sample rate (Hz) — plenty for retro SFX, half the file size of 44.1k

def _clamp(x):  # to [-1, 1]
    return -1.0 if x < -1.0 else (1.0 if x > 1.0 else x)

def write_wav(path, samples):
    """samples: iterable of floats in [-1, 1] -> 16-bit mono PCM WAV."""
    with wave.open(path, "w") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        frames = bytearray()
        for s in samples:
            v = int(_clamp(s) * 32767.0)
            frames += struct.pack("<h", v)
        w.writeframes(bytes(frames))

def env_ad(n, attack, decay):
    """Linear attack then exponential-ish decay envelope of length n samples."""
    a = max(1, int(attack * SR))
    out = []
    for i in range(n):
        if i < a:
            out.append(i / a)
        else:
            t = (i - a) / max(1, (n - a))
            out.append(math.exp(-4.5 * t))
    return out

def square(t, freq):
    return 1.0 if math.sin(2 * math.pi * freq * t) >= 0 else -1.0

def sine(t, freq):
    return math.sin(2 * math.pi * freq * t)

def tone(freq, dur, vol=0.5, kind="square", a=0.005, d=None, f_end=None):
    """A single enveloped tone. Optional linear pitch sweep to f_end."""
    n = int(dur * SR)
    if d is None:
        d = dur
    env = env_ad(n, a, d)
    out = []
    for i in range(n):
        t = i / SR
        fr = freq if f_end is None else (freq + (f_end - freq) * (i / n))
        # integrate-free sweep is fine for short SFX (slight phase error inaudible)
        val = square(t, fr) if kind == "square" else sine(t, fr)
        out.append(val * env[i] * vol)
    return out

def noise(dur, vol=0.5, a=0.002, d=None, rng=None):
    n = int(dur * SR)
    if d is None:
        d = dur
    env = env_ad(n, a, d)
    r = rng or random
    return [ (r.uniform(-1, 1)) * env[i] * vol for i in range(n) ]

def mix(*tracks):
    """Sum equal-length-or-not tracks (sample-wise, zero-padded)."""
    n = max(len(t) for t in tracks)
    out = [0.0] * n
    for t in tracks:
        for i, s in enumerate(t):
            out[i] += s
    return out

def seq(*tracks):
    out = []
    for t in tracks:
        out.extend(t)
    return out

def main():
    os.makedirs("assets/sfx", exist_ok=True)
    random.seed(1337)

    # ── Short gameplay SFX ──────────────────────────────────────────────────
    sfx = {}

    # Jump: quick upward square chirp.
    sfx["jump"] = tone(330, 0.14, vol=0.35, kind="square", f_end=620, d=0.13)

    # Nail attack: a short airy swish (filtered-ish noise) + a low blip.
    sfx["attack"] = mix(noise(0.10, vol=0.22, d=0.09),
                        tone(180, 0.08, vol=0.18, kind="square", f_end=120))

    # Parry: bright metallic ting (two high sine partials).
    sfx["parry"] = mix(tone(1320, 0.22, vol=0.30, kind="sine", d=0.21),
                       tone(1980, 0.22, vol=0.16, kind="sine", d=0.18))

    # Player hurt: low square growl + noise burst.
    sfx["hurt"] = mix(tone(140, 0.22, vol=0.32, kind="square", f_end=90),
                      noise(0.16, vol=0.20, d=0.14))

    # Enemy takes a hit: short mid thud.
    sfx["enemy_hit"] = mix(tone(260, 0.07, vol=0.28, kind="square", f_end=190),
                          noise(0.05, vol=0.12))

    # Enemy dies: descending noisy burst.
    sfx["enemy_die"] = mix(tone(300, 0.30, vol=0.26, kind="square", f_end=70, d=0.29),
                          noise(0.26, vol=0.18, d=0.24))

    # Dash: fast white-noise whoosh.
    sfx["dash"] = noise(0.18, vol=0.26, a=0.004, d=0.15)

    # Pickup: cheerful two-note coin blip.
    sfx["pickup"] = seq(tone(880, 0.06, vol=0.28, kind="square"),
                        tone(1320, 0.10, vol=0.28, kind="square"))

    # Checkpoint: gentle rising 3-note arpeggio (sine).
    sfx["checkpoint"] = seq(tone(523, 0.10, vol=0.26, kind="sine"),
                           tone(659, 0.10, vol=0.26, kind="sine"),
                           tone(784, 0.16, vol=0.26, kind="sine"))

    # Door: low soft whoosh into a chime.
    sfx["door"] = mix(noise(0.30, vol=0.16, d=0.28),
                      seq([0.0] * int(0.08 * SR),
                          tone(440, 0.22, vol=0.20, kind="sine")))

    # Level up: bright ascending arpeggio.
    sfx["levelup"] = seq(tone(523, 0.10, vol=0.28, kind="square"),
                        tone(659, 0.10, vol=0.28, kind="square"),
                        tone(784, 0.10, vol=0.28, kind="square"),
                        tone(1046, 0.22, vol=0.30, kind="square"))

    # Boss hit: heavier thud than a normal enemy.
    sfx["boss_hit"] = mix(tone(160, 0.12, vol=0.34, kind="square", f_end=110),
                         noise(0.10, vol=0.18))

    # Boss death: big descending boom + long noise tail.
    sfx["boss_die"] = mix(tone(220, 0.9, vol=0.34, kind="square", f_end=45, d=0.88),
                         noise(0.8, vol=0.24, d=0.78))

    # Focus / heal: a warm swelling chime (channel complete).
    sfx["focus"] = seq(tone(392, 0.12, vol=0.22, kind="sine"),
                       tone(523, 0.12, vol=0.24, kind="sine"),
                       tone(659, 0.26, vol=0.26, kind="sine"))

    # UI move/confirm blips for menus.
    sfx["ui_move"]    = tone(440, 0.05, vol=0.20, kind="square")
    sfx["ui_confirm"] = seq(tone(660, 0.05, vol=0.22, kind="square"),
                            tone(990, 0.08, vol=0.22, kind="square"))

    for name, data in sfx.items():
        write_wav(f"assets/sfx/{name}.wav", data)

    # ── Ambient music loops (seamless ~8s drones) ───────────────────────────
    def drone(root, dur, partials, vol, wobble=0.0):
        n = int(dur * SR)
        out = [0.0] * n
        for (mult, amp) in partials:
            f = root * mult
            for i in range(n):
                t = i / SR
                # subtle vibrato so the pad doesn't feel dead
                fr = f * (1.0 + wobble * math.sin(2 * math.pi * 0.13 * t))
                out[i] += math.sin(2 * math.pi * fr * t) * amp
        # loop-safe fade at the seams
        fade = int(0.25 * SR)
        for i in range(fade):
            g = i / fade
            out[i] *= g
            out[n - 1 - i] *= g
        return [s * vol for s in out]

    # Surface: warm major-ish pad (A2 root with fifth + octave).
    write_wav("assets/sfx/music_surface.wav",
              drone(110.0, 8.0, [(1, 0.5), (1.5, 0.28), (2, 0.18), (3, 0.08)],
                    vol=0.22, wobble=0.004))

    # Corrupted: darker, detuned drone (low root + minor-ish color + slow beat).
    write_wav("assets/sfx/music_corrupted.wav",
              drone(73.42, 8.0, [(1, 0.5), (1.19, 0.22), (2, 0.16), (2.4, 0.10)],
                    vol=0.20, wobble=0.010))

    # Misty Hollow (Transition): a foggy mid drone with a faintly uneasy partial —
    # sits tonally between the warm Surface and the dark Corrupted.
    write_wav("assets/sfx/music_transition.wav",
              drone(92.50, 8.0, [(1, 0.5), (1.33, 0.20), (2, 0.15), (2.67, 0.08)],
                    vol=0.20, wobble=0.007))

    print(f"Wrote {len(sfx) + 3} files to assets/sfx/")

if __name__ == "__main__":
    main()
