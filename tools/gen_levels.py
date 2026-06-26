#!/usr/bin/env python3
"""Generate Ashen Depths level files with exact tile widths.

Edit the LEVELS data below and re-run:  python3 tools/gen_levels.py
Legend: '#' solid, '.' empty, 'P' player spawn, 'E' enemy spawn,
        '^' spike, 'D' door, 'C' checkpoint, 'B' boss spawn.
"""
import os

W, H = 50, 18           # tiles
GROUND_ROWS = 3         # solid rows at the bottom

def build(platforms, player, enemies, spikes=None, doors=None, checkpoints=None,
          boss=None):
    grid = [['.' for _ in range(W)] for _ in range(H)]
    # ceiling + side walls
    for x in range(W):
        grid[0][x] = '#'
    for y in range(H):
        grid[y][0] = '#'
        grid[y][W - 1] = '#'
    # ground
    for y in range(H - GROUND_ROWS, H):
        for x in range(W):
            grid[y][x] = '#'
    # platforms: (row, col_start, col_end_inclusive)
    for (r, c0, c1) in platforms:
        for x in range(c0, c1 + 1):
            grid[r][x] = '#'
    # hazards / transitions / checkpoints (placed before spawns so spawns win
    # any overlap)
    for (sr, sc) in (spikes or []):
        grid[sr][sc] = '^'
    for (dr, dc) in (doors or []):
        grid[dr][dc] = 'D'
    for (cr, cc) in (checkpoints or []):
        grid[cr][cc] = 'C'
    # spawns (placed last so they win any overlap with hazards/transitions)
    pr, pc = player
    grid[pr][pc] = 'P'
    for (er, ec) in enemies:
        grid[er][ec] = 'E'
    if boss is not None:
        br, bc = boss
        grid[br][bc] = 'B'
    return "\n".join("".join(row) for row in grid) + "\n"

LEVELS = {
    "surface.txt": build(
        platforms=[(7, 42, 46), (8, 22, 26), (9, 20, 25),
                   (10, 36, 41), (11, 12, 16), (12, 28, 32), (13, 4, 8)],
        player=(13, 2),
        enemies=[(14, 14), (14, 30), (6, 44)],   # two on the ground, one on a high platform
        spikes=[(14, 18), (14, 19), (14, 20)],   # a small spike pit on the ground
        doors=[(14, 47)],                        # exit door near the right edge
        checkpoints=[(14, 24), (14, 40)],        # two rest shrines on the ground
    ),
    "transition.txt": build(
        platforms=[(7, 10, 14), (8, 30, 35), (9, 18, 22), (10, 40, 44),
                   (11, 24, 28), (12, 13, 17), (12, 36, 40)],
        player=(13, 2),
        enemies=[(14, 12), (14, 33), (6, 12)],   # foggy mid-area, no boss
        spikes=[(14, 25), (14, 26), (14, 27)],
        doors=[(14, 47)],
        checkpoints=[(14, 20), (14, 38)],
    ),
    "corrupted.txt": build(
        platforms=[(6, 30, 34), (8, 24, 28), (9, 42, 45),
                   (10, 14, 18), (11, 32, 37), (12, 6, 9)],
        player=(13, 2),
        enemies=[(14, 8), (14, 24), (7, 26)],
        spikes=[(14, 21), (14, 22)],             # moved clear of the boss arena
        doors=[(14, 47)],
        checkpoints=[(14, 16), (14, 30)],        # two rest shrines on the ground
        boss=(14, 40),                           # The First Corruption — open arena near the far end
    ),
}

out_dir = os.path.join(os.path.dirname(__file__), "..", "assets", "levels")
os.makedirs(out_dir, exist_ok=True)
for name, text in LEVELS.items():
    with open(os.path.join(out_dir, name), "w") as f:
        f.write(text)
    print(f"wrote {name}: {text.count(chr(10))} rows x {W} cols")
