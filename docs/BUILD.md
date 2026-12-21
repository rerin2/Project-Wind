# Build Guide (Windows)

Every command here was run on Windows 11 Pro (10.0.26200) on 2026-10-27, with the results noted.

## 1. Install the toolchain

These are the `winget` commands used to set up the verified environment:

```powershell
winget install --id Kitware.CMake -e
winget install --id Ninja-build.Ninja -e
winget install --id Git.Git -e
winget install --id Microsoft.VisualStudio.2022.BuildTools -e --override "--quiet --wait --norestart --add Microsoft.VisualStudio.Workload.VCTools --includeRecommended"
```

Open a **new** terminal afterwards so `cmake`, `ninja`, and `git` are on `PATH`.

| Tool | Verified version |
|---|---|
| MSVC (VS 2022 Build Tools) | 19.44.35229 x64 |
| CMake | 4.4.4 (presets need ≥ 3.25) |
| Ninja | 1.13.2 |
| Git | 2.56.0 |

If Windows blocks the `.ps1` scripts, allow local scripts for your user once:
`Set-ExecutionPolicy -Scope CurrentUser RemoteSigned`.

## 2. Build

```powershell
.\scripts\build.ps1                         # Debug  -> build\windows-debug
.\scripts\build.ps1 -Preset windows-release # Release -> build\windows-release
```

`build.ps1` loads the MSVC x64 developer environment (`scripts\dev_environment.ps1`), then runs the CMake presets. The first configure clones SDL3, SDL3_ttf (with its FreeType submodule), spdlog, nlohmann/json, and GoogleTest.

Doing the same by hand, from any PowerShell:

```powershell
. .\scripts\dev_environment.ps1     # dot-source: puts cl.exe on PATH
cmake --preset windows-debug
cmake --build --preset windows-debug
```

Executables are written to `build\<preset>\bin\`.

## 3. Test

```powershell
.\scripts\run_tests.ps1             # = ctest --preset windows-debug
```

Like `build.ps1`, `run_tests.ps1` loads the MSVC developer environment first, so it also works on a PC where `ctest` comes only with Visual Studio and is not on `PATH`. When running `ctest` by hand, dot-source `scripts\dev_environment.ps1` first.

The run on 2026-12-21 (phase 19d) passed 1156/1156 tests: GoogleTest cases for the shared, client and validator modules, including a full check of the repository's real `content/` folder. What the tests cover, the latest results and the play-test list: [TESTING.md](TESTING.md).

## 4. Run

```powershell
.\scripts\run_client.ps1                    # close the window to quit
.\scripts\run_client.ps1 --width 1600 --height 900
```

Pass `-Preset windows-release` to run the Release build. The client lists its options with `--help`.

Without `--new-game` or `--continue` the game opens on the title screen (new game, continue, settings, quit). A new game starts in the village.

Controls (default keys; change them in Settings → keys):

| Key | Action |
|---|---|
| Arrow keys / WASD | move |
| Shift (held) | run |
| J / Z | attack (press again for the combo) |
| Space / K / X | dodge |
| L / C | cast the chosen spell (hold for the comet beam) |
| Q | next spell |
| E | talk, rest at a cat-nip cushion |
| 1–4 | quick item slots |
| I | bag |
| Esc / Tab | pause menu (bag, equipment, spells, stats, quests, settings) |
| Enter / Esc | confirm / back in menus; skip the boss entrance scene |
| F3 / F4 | debug panel / collision boxes |
| F5 / F6 | skip 3 hours / next weather (checks) |
| F7 | UI test panel |
| F12 | screenshot |

Close the window to quit (the pause menu can also go back to the title).

Screenshots go to `%APPDATA%\ProjectWIND\screenshots` (640×360 BMP). For automated checks, save frames without pressing keys:

```powershell
.\scripts\run_client.ps1 --screenshot-at 60 --max-frames 65 --screenshot-dir .\shots
```

The client reads content from the repository's `content/` folder by default (path baked in at build time). To use another copy or map:

```powershell
.\scripts\run_client.ps1 --content-dir D:\wind\content --map maps/test_meadow.json
```

## Regenerating test content

The placeholder art and test map are produced by a script (original shapes, no third-party assets):

```powershell
powershell -NoProfile -File tools\test_content\generate_test_content.ps1
```

It rewrites the pictures (such as `content/tilesets/test_tiles.bmp`, `content/ui/ui_frames.bmp`, `content/sprites/test_hero.bmp`). **Maps that already exist are kept**, because monsters and cushions are placed by hand; add `-OverwriteMaps` only to reset them to the script's simple first version. The tileset, sprite and UI theme JSON files are hand-edited and not touched. The village (18a) has its own script, `tools\test_content\generate_village_content.ps1`: it rewrites `content/tilesets/village_tiles.bmp` and the pictures in `content/npcs/`, and keeps `content/maps/village.json` in the same way; the tileset, NPC and dialogue JSON files are hand-edited. Re-run the tests afterwards.

## Checking content

After adding or changing anything in `content/`:

```powershell
.\build\windows-debug\bin\wind_content_validator.exe
```

It lists every broken file and reference, or prints `0 problem(s)`. The same check runs as part of the tests. What it checks: [ENGINE.md](ENGINE.md) "Checking all content". If you rename or remove an item, spell, cushion or map, also add a line to `content/save_aliases.json` ([SAVE_FORMAT.md](SAVE_FORMAT.md) section 4.1).

Smoke-test flags (used for verification, not gameplay):

- `wind_client --max-frames N` closes the window after N frames.
- `wind_client --screenshot-at N` saves a screenshot after frame N (repeatable); `--screenshot-dir DIR` picks the folder.
- `wind_client --fx-stress N` keeps about N extra particles on screen (0–4000) to check particle performance on the F3 panel.
- `wind_client --light-stress N` adds N lights (0–64) around the start of a lit map, e.g. `--map maps/cave.json --light-stress 32`.
- `wind_client --press f6@60` taps a key at a frame (repeatable; keys f3 f4 f5 f6 f7 f12 space shift enter esc up down left right), e.g. to check F5/F6 without pressing keys.
- `wind_client --hold shift@20-290` holds a key from frame 20 to 290 (repeatable, same key names), e.g. `--auto-move right --hold shift@20-290` runs until exhausted.
- `wind_client --time H --weather ID` starts at hour H (0 to below 24) with weather ID from the map table, e.g. `--time 18.5 --weather rain`.
- `wind_client --auto-move right` holds Right for the whole run; with `--map maps/test_meadow.json` (a new game starts in the village since 18a) the hero walks along the meadow path into the forest (map travel check without pressing keys). The cave is at the forest path's right end since 19a; there is no spawn option, so to start next to it copy `content/` to a scratch folder, move the forest's `default` spawn to (32, 19) and pass `--content-dir`.

## Troubleshooting

- **`cl.exe` not found / Ninja picks the wrong compiler:** run the build from `scripts\build.ps1`, or dot-source `scripts\dev_environment.ps1` first.
- **First configure fails while cloning:** FetchContent needs network access to github.com.
- **Header changes do not rebuild `.cpp` files (stale objects):** Ninja learns header dependencies from `cl /showIncludes` lines and matches them with a prefix detected at configure time (`msvc_deps_prefix` in `build\<preset>\CMakeFiles\rules.ninja`). On Korean Windows `cl` printed Korean (`참고: 포함 파일:`) or English (`Note: including file:`) depending on whether output was redirected, so every object had `#deps 0`. `scripts\dev_environment.ps1` now sets `VSLANG=1033` (English) for configure and build. Check with `ninja -t deps <obj>` in the build folder (it should list headers). If an old build folder still has the Korean prefix: delete `build\<preset>\CMakeFiles\<cmake version>` (compiler detection only, dependencies stay), run `scripts\build.ps1`, then `cmake --build --preset <preset> --clean-first` once.
- **Changing a dependency version:** edit `cmake/Dependencies.cmake`, update `DEPENDENCIES.md`, then delete `build\<preset>` and reconfigure.
