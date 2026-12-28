# Testing (spec 20, 24)

How Project WIND is tested, what the latest run showed, and which tests back each item of the first playable checklist (MASTER_SPEC section 24).

## 1. Kinds of checks

| Kind | What it covers | How to run |
|---|---|---|
| Unit tests (GoogleTest) | Pure rules in `shared` and the SDL-free parts of `client`: movement, collision, damage, AI, progression, items, saves, quests, timelines such as the boss intro, and the zoom window | `.\scripts\run_tests.ps1` |
| Content tests | Every loader rejects bad files without crashing. `ContentAudit` checks the real `content/` folder: references, pictures, sounds, exits, and (19d) whether everything can be reached on foot | same; or `.\build\windows-debug\bin\wind_content_validator.exe` |
| Replay tests | Same seed + same inputs → same simulation (11d, combat dice) | same |
| Smoke runs | The real client opens a map for N frames and closes: `--new-game --map maps/X.json --max-frames 300 --no-audio`. The log must have no `[warning]`, `[error]` or `[critical]` line | by hand, see BUILD.md "Checking content" |
| Scripted screen checks | `--hold`, `--press`, `--type` and `--screenshot-at` drive the client without a person; the screenshots are looked at | by hand, few per task (they are expensive to read) |
| Play test | A person plays from the title to the boss | section 4 |

Rules (CLAUDE.md): do not delete or disable a test to get a green build; tests for `Foo` live in `foo_tests.cpp`; a result is only reported as passed when it was actually run.

## 2. Latest results (2026-12-21, phase 19d-1)

- `scripts/build.ps1`: success (Debug, MSVC, no warnings in project code).
- `scripts/run_tests.ps1`: **1157 / 1157 passed** (rerun 2026-12-29 after the level-cost change; with the queen's two new patterns, `pillar_ring_tests` and the new loader, monster and field-combat tests).
- `wind_content_validator content`: **73 file(s) checked, 0 problem(s)** (with the new reach check).
- Smoke runs, 300 frames each, new game: `village`, `test_meadow`, `test_forest`, `cave` all entered with 0 warnings or errors. A cave save written by the new game was loaded again with `--continue`.

### Reach check (19d)

`world::reachable_from` (`shared/src/world/map_reach.cpp`) spreads from a spawn point over walkable tiles, one step up, down, left or right (never diagonally, so it never counts a gap a body may not fit through). The validator runs it from **every** spawn point of every map. It reports any exit, other spawn point or entity (monster, cushion, villager, dummy, fog gate) that cannot be reached. A blocking entity (villager, dummy) counts as reached when a tile next to it is reached. Fog gates count as open, as they are outside a boss fight. Result on the real content: nothing is cut off. The cave has two single walkable tiles closed in by walls, (10, 1) and (2, 11), with nothing on them, so they are harmless.

Together with the exit check (every exit points to an existing map and spawn point), this means: from the village you can walk village → meadow → forest → cave and back, and from any arrival point you can reach everything in that map.

## 3. First playable checklist evidence (spec 24)

| Item | Phases | Main tests and checks |
|---|---|---|
| Windows client runs | 0–1 | smoke runs above |
| CMake build and tests | 0 | `build.ps1`, `run_tests.ps1` |
| Own game loop | 1 | `frame_clock_tests`, `game_clock_tests` and the smoke runs |
| Tile map rendering | 1, 3 | `map_loader_tests`, `map_checks_tests`, screenshots |
| Server/ENet removed | 2 | `RepositoryContentHasNoProblems`, no ENet in CMake |
| Free 8-way movement, wall sliding | 2 | `player_motion_tests`, `tile_collision_tests` |
| Dodge | 2 | `player_motion_tests` |
| Run and stamina | 8 | `stamina_tests` |
| Particles | 4 | `particle_pool_tests`, `particle_emitter_tests`, `particle_effect_loader_tests`, `--fx-stress` |
| Lighting, day and night | 5–6 | `field_lighting_tests`, `light_animation_tests`, `day_cycle_tests`, `--light-stress` |
| Weather | 6 | `weather_system_tests`, `weather_loader_tests`, F6 runs |
| Screen transitions | 7 | `screen_fade_tests`, `iris_mask_tests`, map travel runs (`--auto-move`) |
| Real-time attack and combos | 9a–9c | `attack_runner_tests`, `damage_tests`, `field_combat_tests` |
| Star magic and MP | 9d–9e, 15b–15d | `spell_caster_tests`, `spell_book_tests`, `field_spells_tests`, `mana_tests` |
| Monster AI and attack warning | 11a–11d, 19a–19b | `monster_tests`, `monster_senses_tests`, `monster_tactics_tests`, `field_boss_tests` |
| Hit feel bundle | 10a–10b | `hit_stop_tests`, `sim_time_scale_tests`, `monster_view_tests` |
| HP, death, respawn | 11c, 12a–12c | `health_tests`, `respawn_trigger_tests`, `fallen_screen_tests` |
| Runes and cushion level-up | 13a–13c, 14e | `level_cost_tests`, `hero_progress_tests`, `rune_wallet_tests` |
| Drops and inventory | 14a–14d | `drop_roll_tests`, `monster_drops_tests`, `inventory_tests` (all-or-nothing), `bag_screen_tests` |
| Three weapons (weight) and equipment | 15a | `equipment_tests`, `weapon_loader_tests`, `heavy_weapon_tests` |
| Korean text and HUD | 8, 12a | `text_layout_tests`, screenshots |
| Save and load (atomic, backup) | 16a–16c | `save_writer_tests`, `save_reader_tests`, `save_migration_tests`, `save_repair_tests`, `--continue` run |
| Title, menus, settings | 15e, 17a–17b | `title_menu_tests`, `title_screen_tests`, `settings_menu_tests`, `settings_file_tests`, `input_gate_tests` |
| Sound effects and music | 17c–17d, 19c | `sound_catalog_loader_tests`, `music_fader_tests`, `field_sounds_tests`, audio run logs |
| Two or more areas with travel | 7, 18a, 19a, 19d | exit and reach checks, travel runs |
| Build and run docs | — | `docs/BUILD.md` (updated 19d) |
| Test results and known limits | — | this file, ENGINE.md "Known limitations" |

The test names above are the files in `shared/tests` and `client/tests`; `ctest -N` lists every case.

## 4. Play test (19d-2, by a person)

Start with `.\scripts\run_client.ps1` and a fresh slot. Write down where it was hard, unclear or broken.

1. Title → new game → name entry → village. Talk to every villager; take the quest.
2. Buy something in the shop; check the rune count and the bag.
3. Walk to the meadow. Fight slimes and frogs; level up at a cushion.
4. Forest: mushrooms and bats. Try each weapon you have and at least one spell.
5. Cave: crystal beetles in the dark. Find the cushion before the boss door.
6. Boss: watch the entrance scene once, skip it once. Note how many tries the fight takes and at which level. Try the crystal pillars both ways (hug her, then run out), and see whether the enraged chain charge can be dodged.
7. After the win: the banner, comet beam learnt, the cave music back. Quit and continue; the boss must stay gone.
8. Hand in the quest in the village.

Questions to answer: Did you ever get stuck or lost? Was a fight unfair or too long? Were there enough runes to level up before the boss? Did any text overflow or any sound feel too loud?

The queen's numbers (HP 480, attack 34) were kept for this play test, as decided with the developer. A full route gives about 2,340 runes (840 without the boss), so she is meant to be fought after some levelling: with the level costs of 2026-12-29 that is about level 6, or level 8 with all four quests.

## 5. Known limitations

The list lives in [ENGINE.md](ENGINE.md) "Known limitations". Things not covered by automatic tests: how sound and music actually sound, the roar pose (checked only in code), and long play balance (section 4).
