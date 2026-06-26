#pragma once

// ── Seven Deadly Sins content table (data-driven placeholder) ────────────────
// The V2 lore: the Dark Magic corrupting the world is fed by the seven deadly
// sins. The finished game plans seven regions, each bound to a sin, each with
// its own boss, signature enemy, and a Bright/Dark world pairing. This table is
// the *scaffolding* — placeholder names and one-line lore the designer can swap
// out later. It is pure data (no raylib/colors.h): the accent colour is stored
// as plain r/g/b bytes and turned into a raylib Color at the draw site.
//
// Nothing in the engine is hard-wired to seven yet; the three playable areas
// (Surface / Misty Hollow / Corrupted) are the vertical slice. This table drives
// the in-game Codex (the Seven Sins page of the map screen) and is the seam the
// rest of the content will hang off.

struct SinRegion {
    const char*   sin;             // the deadly sin
    const char*   region;          // its region name
    const char*   boss;            // the region's boss
    const char*   signatureEnemy;  // the sin's signature foe
    const char*   world;           // "Bright" or "Dark" leaning of the pairing
    const char*   desc;            // one-line lore hook
    unsigned char r, g, b;         // accent colour (built into a Color at draw time)
};

static const SinRegion SINS[] = {
    {"Pride",    "The Gilded Spire",    "Vainglory, the Mirror King", "Gilded Sentinel",
     "Bright", "Light turned to blinding vanity; reflections that strike back.",      230, 200, 90},
    {"Greed",    "The Hoard Depths",   "Aurum, the Coin-Glutton",    "Tarnished Hoarder",
     "Dark",  "The Ash itself was minted here; everything has a price in blood.",     200, 170, 60},
    {"Wrath",    "The Emberscar",       "Pyrrhos, the Unquenched",    "Ember Berserker",
     "Dark",  "A wound in the world that will not stop burning.",                    210, 70,  50},
    {"Envy",     "The Pale Mire",       "Livith, the Hollow Twin",    "Mirewraith",
     "Dark",  "It wears the faces of those you have lost.",                          80,  170, 120},
    {"Lust",     "The Rose Bramble",    "Carnath, the Thorned Heart", "Bramble Siren",
     "Bright", "Beauty grown barbed; every bloom conceals a hook.",                  220, 110, 170},
    {"Gluttony", "The Maw Warrens",     "Vorrik, the Devouring",      "Gorge Crawler",
     "Dark",  "Tunnels chewed through the earth by something never sated.",          150, 120, 70},
    {"Sloth",    "The Drowsing Vault",  "Umbra, the Still Sleeper",   "Dust Lurker",
     "Dark",  "Time pools like deep water; even the dead forget to rot.",            120, 130, 175},
};
static constexpr int SIN_COUNT = (int)(sizeof(SINS) / sizeof(SINS[0]));
