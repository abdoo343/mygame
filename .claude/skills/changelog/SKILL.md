---
name: changelog
description: Generate or update CHANGELOG.md from git history. Invoked when the user asks to update the changelog, document a new feature, or after completing a game feature (F1, F2, etc.).
---

You are writing the changelog for **Ashen Depths** — a 2D Hollow Knight-inspired platformer in C++/Raylib with a Dark Magic lore system.

## Instructions

1. Run `git log --oneline` to see all commits.
2. Group commits by feature milestone (F1, F2, F3…) or by date if no milestone prefix.
3. Write or update `CHANGELOG.md` in the project root using the format below.
4. Append new entries at the TOP of the file (newest first).
5. After writing, tell the user what was added in one sentence.

## Format

```markdown
# Changelog — Ashen Depths

## [F<N> — <Feature Name>] — YYYY-MM-DD
### Added
- <what was added>
### Changed
- <what changed from before>
### Fixed
- <bugs fixed, if any>
```

## Rules
- Write in English, concise bullet points.
- Do NOT include internal refactor details the player would never notice.
- Focus on gameplay-visible changes: mechanics, feel, visual effects, new systems.
- For physics/feel changes, describe the player experience ("jump now has variable height and coyote time"), not the raw numbers.
