# Changelog

## Unreleased

### Level-up cost (19d-2 balance)
- Early levels are cheaper: cost `100 + 10·(L−1) + 2·(L−1)²` (was 40 and 6). Each step grows 10–16 % up to level 16 instead of 46 % on the first one; level 1 → 10 now takes 1,668 runes in all (was 3,564).
- 1157 CTest tests; `wind_content_validator` reports 0 problems.

### Phase 19d-1 — whole-game checks
- Two new crystal queen patterns (decided with the developer): **crystal pillars** rise on a ring around her after 0.9 s of red ground circles (safe hugging her or far away), and when enraged a **chain charge** of three re-aimed charges. Attack files gain optional `ring` and `chain` blocks (loader, validator `ring.burst_fx`, tests). New sound `crystal_burst`, effect `fx/crystal_pillar.json`, pixel pillars with a violet light.
- Reach check: the content validator now walks every map from every spawn point (`world::reachable_from`, four directions) and reports any exit, spawn point or entity that cannot be reached on foot. The real content has none.
- `docs/TESTING.md`: kinds of checks, latest results, evidence for each item of the first playable checklist, and the play-test list for 19d-2. All checklist items in spec 24 are ticked.
- `docs/BUILD.md`: current test count, title screen, and the full key table.
- Rule (CLAUDE.md, spec 2.4): files are split by class and job, not by line count.
- 1156 CTest tests; `wind_content_validator` reports 0 problems; smoke runs of all four maps and a `--continue` load show no warnings.

### Phase 19c — boss show
- Entrance scene when the fog gate closes: black bars, camera to the queen, smooth 2× zoom, roar (new sound `boss_roar`), title card. Game time stops during it, and Enter or Esc skips it. It plays on every try.
- Boss HP bar at the bottom centre: fills up after the scene, slow damage trail, 50 % enrage notch, changes colour when she is enraged.
- New synthesised boss song `boss`; after a win the music rests for 2.5 s before the cave song returns.
- Win: slow motion, big shake and a white flash that follows the flash setting.
- The queen glows violet, brighter when she roars or winds up. Large monsters get wider shadows.
- Engine: `Renderer::apply_zoom` enlarges the drawn world before the HUD. Monster `boss` blocks take optional `music`, `epithet` and `roar_sfx`, and the validator checks them.
- 1140 CTest tests; `wind_content_validator` reports 0 problems.

### Phase 19b — the crystal queen
- Boss 수정 여왕 갑옷벌레 `crystal_queen` in the cave boss room: slam up close, 200 px charge from afar, and at half HP she speeds up (× 1.35) and adds a 3-shard fan. 1,500 runes, and she teaches 혜성 광선 (comet beam).
- Monster attack choice by distance and HP phase, in data: attack entries may be `{ "path", "min_range", "max_range", "enraged_only" }`, plus `enrage` and `boss` blocks. Projectiles gain `spread_degrees`. Existing monsters behave and replay exactly as before.
- New map entity `boss_gate`: a fog wall seals the boss door while the fight runs and opens when the boss or the hero falls.
- Defeated bosses are saved in `world_flags` (`boss:<map>/<id>`) and never return; the save schema stays at version 3. Defeating a boss saves to the auto slot.
- The content validator checks that boss spells exist and that fog gates guard a boss.
- 1120 CTest tests; `wind_content_validator` reports 0 problems.

### Phase 19a — crystal cave
- New map `maps/cave.json` (수정 동굴, 44×30) at the right end of the forest path (iris): five halls, a dead-end grotto, cushion `cave_cushion` before an empty boss room, 21 lights, 12 monsters. Village → meadow → forest → cave is one road.
- The phase 5 test cave and its meadow entrance are removed; `save_aliases.json` maps `maps/test_cave.json` to `maps/cave.json`.
- New monster 수정 갑옷벌레 `crystal_beetle` (armoured, long charge; data only) with `attacks/beetle_charge.json`, `fx/crystal_burst.json` and a new material `crystal_shard` (icon 9).
- Cave tiles 22 `cave_floor`, 23 `cave_wall`, 24 `crystal`. New generator `tools/test_content/generate_cave_content.ps1` draws the beetle and the cave and refuses a layout where the exit cannot reach every monster, the cushion and the boss room.
- 1088 CTest tests; `wind_content_validator` reports 0 problems.

### Phase 18d — quest list and villager marks
- New 퀘스트 tab in the pause menu: accepted quests (ready to claim, then active, then finished) with goals and reward.
- Villagers show "!" when they have a quest to give and "?" when they owe a reward, read from their dialogue, so new
  quests need no extra data. New picture `npcs/quest_marks.bmp`.
- The menu window is 26 px wider (222 px of content) and tab cells follow their text, so six tabs fit.
- Split with no behavior change: `FieldSprites` out of `FieldState`, app `world_drawing` out of `FieldPlay`.
- Phase 18 is complete; a new test claims a reward, saves, loads and is refused a second one. 1085 CTest tests.

### Phase 18c — quests
- Four quests (talk, defeat, collect, visit) from 단우, 모카 and 솔. Rewards are paid once and all-or-nothing.
- **Save format version 3**: new `quests` list; version 2 saves load with no quests accepted. `save_aliases.json` has a
  `quests` table, and `repair_save` matches saved counts to changed goals.
- New content format `quests/catalog.json`; dialogues gained `starts`, choice `if` and node `quest`
  (`accept` / `claim` + `if_full`). `wind_content_validator` checks quests and their links.
- New: `wind/quest/*`, `quest_loader`, `dialogue_flow` (split from `dialogue_loader`), `QuestKeeper`, `DialogueRules`,
  app `QuestAlerts`; text lines in `LootToasts`; sound `ui_quest`.
- 1079 CTest tests.

### Phase 18b — shop
- 모카 sells potions, two weapons and three spells for runes and buys items back at 75 %. Every trade is
  all-or-nothing (`wind/shop/trade`); the save format is unchanged.
- New content format `shops/*.json`; new optional fields: item `price`, NPC `shop`, dialogue node `opens`.
  `wind_content_validator` checks shops and their links to NPCs and dialogues.
- New: `ShopCounter`, `ShopScreen`, app `ShopPanel`, `ShopView` and `VillagerPanel` (dialogue, then shop);
  sound `ui_trade`. Item and spell texts moved to `app/item_text`, the rune diamond to `ui_rune`.
- 1052 CTest tests.

### Content safety (between 18a and 18b)
- Old saves survive content changes: `content/save_aliases.json` (renamed or removed items, spells, cushions, maps)
  and `repair_save` (blocked position, buried rune trace, lowered stack limit, unusable slots) run before the content
  check. Unknown names that are not in the table still count as corrupt.
- New tool `wind_content_validator` checks every content file and the references between them; also run as a test.
- The content generators keep existing maps; `-OverwriteMaps` resets them.
- 1024 CTest tests.

### Phase 18a — village, NPCs and dialogue
- New map `maps/village.json` (start of a new game) joined to the meadow; new tileset, three NPCs with portraits,
  music `village`, sound `ui_talk`. All original, made by `generate_village_content.ps1` and `synth_village.cs`.
- New content formats: `npcs/*.json` and `dialogue/*.json`, validated as untrusted input (broken links, unreachable
  nodes and endless talks are rejected); map entity type `npc`.
- New: `game/world/npc`, `FieldTalk`, `DialogueBox`, `NpcView`, app `DialoguePanel` and `DialogueView`;
  `PlayerMotion` can be `in_dialogue`. `HudInfo::rest_prompt` became the general `prompt` text.
- Meadow: the north road leads to the village; two slimes standing on it moved aside.
- 998 CTest tests.

### Phase 17d — field sounds and area music
- Sound ids in data: attack/spell `sfx` (swing or release) and new `hit_sfx`, tileset `footstep`, map
  `ambience.music`. One shape rule for all of them (`wind/content/sound_id`), also used by the sound catalog.
- `game/presentation/FieldSounds` collects ids from field events (swing, cast, beam start, hit, critical,
  hero hit, dodge, monster vanish) and footsteps (`StrideCounter`, `footstep_at`); app `FieldAudio` plays them
  and crossfades the music when the map's id changes. Hit sounds travel in `HitEvent::sound`.
- 16 new synthesized effects and two tracks (`forest`, `cave`); synth code split into
  `tools/test_content/synth/*.cs` (the 17c files are unchanged byte for byte). Map generator writes `music`.
- `--log-level debug` logs each `Sound: id`.
- 967 CTest tests.

### Phase 17c — audio engine, menu sounds, test music
- Our own audio rules on plain SDL3 audio streams (decision 0011, no new dependency): 16 effect voices with a
  per-sound limit and pitch jitter, 2 music decks with an equal-power crossfade, seamless music loops,
  master/music/effects volume from the settings (squared curve). Audio failures only log; the game keeps running.
- New `content/audio/sounds.json` catalog (ids → WAV file, volume, max voices, pitch jitter), validated as
  untrusted input. Game data refers to sound ids.
- Menu cues (move / confirm / back) on the title, slot list, settings, pause menu, cushion menu; opening the
  pause menu plays confirm. Title music `title`, field music `meadow`, 1.5 s crossfade between them.
- Synthesized test sounds: `tools/test_content/generate_test_audio.ps1` (3 effects, 2 looping tracks).
- New option `--no-audio`. New: `engine/audio/` (`SoundCatalog`, loader, `VoicePool`, `MusicFader`,
  `audio_volumes`, `SoundBuffer`, `SdlAudio`), `game/ui/ui_sound_cue`, app `ui_sounds`; `SettingsKeeper` takes
  `SettingsTargets`.
- 950 CTest tests.

### Pause menu system tab cleanup (after 17b)
- 타이틀로 and 게임 끄기 now ask first in a small confirm box ("저장하지 않은 진행은 사라져요") with the cursor on
  돌아가기, so Enter twice never leaves by accident; Esc closes only the box.
- The system tab cursor starts on 설정 every time instead of 게임 끄기.
- 924 CTest tests.

### Phase 17b — settings screen and settings file
- 설정 on the title and in the pause menu's system tab opens a settings screen: window mode (windowed / borderless
  fullscreen), window scale, VSync, frame limit (30/60/120/144/none), shake and flash 0–100 %, master/music/effects
  volume (saved, heard from 17c) and key settings.
- Key settings: 16 actions × 3 keys; a key already used elsewhere swaps places; Esc, Enter, Backspace and F-keys are
  reserved. Menus now use their own Ui direction actions (arrows + current move keys).
- Changes apply only on 적용, which writes `settings.json` atomically (`SAVE_FORMAT.md` section 7); closing with
  unapplied changes asks first. Bad fields reset only themselves; bad keys reset all keys.
- `--width`/`--height`/`--shake`/`--flash` now win for one run only; new `--settings-dir`. Fixed a debug-build stop
  when only `--width` or `--height` was given.
- New: `engine/input/key_names`, `engine/platform/FramePacer`, `SdlPlatform` display/vsync, `KeyBindingSet`,
  `GameSettings`, `settings_file`, `SettingsMenu`, `KeyBindingSheet`, app `SettingsKeeper`, `SettingsPanel`,
  `settings_view`. More `Key`s (A–Z, 0–9, Ctrl, Alt).
- 921 CTest tests.

### Phase 17a — title screen, slots, hero name, back to title
- The game now opens on a title screen: the meadow at dusk slowly panning behind a gold "Project WIND" logo that
  drops in, with 새 게임 / 이어하기 / 설정 (17b) / 게임 끄기.
- 새 게임 and 이어하기 pick one of three slots (name, level, area, play time, or damaged / newer version). A new game
  asks before overwriting a save, then asks for the heroine's name (Korean or English via the IME, 1–12 characters,
  empty = "나비") and saves the slot right away.
- 타이틀로 in the pause menu's system tab now returns to the title (no save, like 게임 끄기).
- Save schema version 2 adds `hero.name`; version 1 files get "나비" through the first migration step.
- Options: plain launch shows the title, `--new-game` starts at once, new `--continue` loads `--slot` at once,
  new `--type text@frame` and `backspace` for scripted checks.
- New: `shared` `progression/hero_name`; text input in `InputState` / `SdlPlatform`; title font; `SlotSummary`,
  `TitleMenu`, `SlotPicker`, `NameEntry`, `TitleScreen`, `TitleBackdrop`; app `TitleScene`, `FieldPlay`
  (the old `ClientApp` loop), `AppContext`, `FrameShots`, title / slot list / name entry views.
- 890 CTest tests.

### Phase 16c — cushion menu save, save icon, fall and region saves
- The cushion menu's 저장 item now works: it saves to the slot and the menu stays open.
- A gold catnip-leaf icon appears in the top-right corner after every save (rest, menu, fall, region change).
- Falling saves main + auto on the same tick the runes are lost, as the woken-up state (last cushion, full HP/MP,
  new trace), so quitting during the fallen screen cannot bring the runes back.
- Walking through an exit into another map saves the auto file at the new entrance.
- Any failed save shows "저장하지 못했다". New: `game/save/wake_place`, `game/world/start_place` (moved out of
  `field_assets`), `game/ui/SaveIcon`, `app/save_icon_view`; `MenuResult::Saved`, `FieldState::take_hero_fell`.
- 854 CTest tests.

### Phase 16b — loading, startup question, rest autosave
- The game now loads slot 1 (or `--slot N`) on start: the newer of main and auto save. The hero starts at the saved
  spot with saved HP/MP, and stats, runes, trace, cushions, spells, bag, gear, quick slots, ground items, clock and
  play time come back. `--save-dir`, `--new-game`; test start options apply only to a new game (warning otherwise).
- Resting at a cushion saves to the slot (shows "저장하지 못했다" if it fails).
- A corrupt save (or one that no longer matches the content) opens a window before the game: Enter loads the backup,
  Esc starts fresh; the broken file is kept as `.corrupt`. A newer-version save shows a notice and quits.
- New: `game/save/` (`capture_save`, `apply_save`, `check_save_content`, `SavePicker`), `StartupQuestion`,
  app `SaveKeeper`, `game_start`, `startup_prompt`; restore functions on `HeroProgress`, `SpellBook`, `GameClock`.
- 846 CTest tests.

### Phase 16a — save format and slot files
- `docs/SAVE_FORMAT.md` (schema version 1). `shared/…/save/`: `SaveData`, `save_to_json` / `save_from_json`
  (shape, ranges, duplicates, paths inside the content folder), `migrate_save` (one step per version),
  `write_file_atomically` / `copy_file_atomically`, `SaveSlots` (slots 1–3, main + auto, `.bak` only from a
  readable file, newer-version files are not overwritten, `restore_backup`, `set_aside` to `.corrupt`).
- `read_json_file` takes an optional size limit (saves: 4 MB). Nothing is connected to the game yet (16b).
- 820 CTest tests.

### Phase 14e — rune trace (phase 14 complete)
- Lost runes now stay where the hero fell (spec 8.3.1, decision 0010). `HeroProgress::fall(map, at)` leaves one
  `RuneTrace` (the old one vanishes, remembered as `last_vanished`), `recover_trace` gives everything back once.
- `FieldRunes` (rewards, fall and trace, recovery within 24 px on the same map, alive and not resting) replaces the
  two rune lines in `FieldState`. `RuneTraceView`: breathing gold pool, circling dots, `fx/rune_trace.json` motes,
  gold light; recovery bursts rune orbs into the hero and shows the "룬을 되찾았다" banner.
- Fallen screen: 64 px band, "잃은 룬 N — 쓰러진 자리에 남았다", "· 되찾지 못한 룬 M개가 사라졌다".
- Cleanup (no behavior change): F3 debug info packed in `field_state.cpp` (287 lines).
- 690 CTest tests.

### Phase 14d — drinking potions
- New hero state `drinking` (transition table, F3). `PotionDrinker`: 0.6 s, effect once at the 0.35 s gulp,
  cancelled by hits (potion lost, no healing). `PlayerMotion::can_drink`, `drink_would_help`, `begin_drink`;
  0.4× walk, no run/attack/cast/dodge while drinking.
- Bag "사용" is live: closes the bag and asks the field; `FieldItems::use` checks first, then takes one potion and
  starts the drink. Refusals: "지금은 마실 수 없다", "이미 가득하다 · 이름".
- `LootNotice::Kind` (picked up, bag full, cannot use, already full); identical warnings within 1 s merge.
- `DrinkView`: potion icon in hand tilting to 70°, `fx/potion_heal.json` / `fx/potion_mana.json` and a short
  coloured light at the gulp. `LootViewSetup` moved to its own header.
- 678 CTest tests.

### Phase 14c — bag screen
- New keys I (open/close bag) and R (sort): `engine::Key::I/R`, SDL mapping, `--press i@N` / `r@N`,
  actions `ToggleBag`, `SortBag`.
- `game::BagScreen` (6 × 4 grid cursor, small menu 사용/버리기/취소 skipping disabled items, commands) and
  `client::BagScreenView` (left panel, rarity borders, counts, details, slide-in). `client::ItemHud` groups the bag
  screen and the 14b notice line and connects them to the game loop; the heroine stands still while it is open.
- Put down and sort are requests carried out by `FieldItems` on the next step. `FieldLoot::put_down` places the whole
  stack 14 px in front (feet if blocked) with `GroundItem::wait_for_leave`, so it is not picked up until the hero
  has been 48 px away.
- `rarity_color` shared by ground glow, slot borders and item names. "사용" stays dimmed until phase 14d.
- Spec: phase 14 now has 14d (drinking potions, 0.6 s) and 14e (rune trace, moved from 14d).
- 663 CTest tests.

### Phase 14b — drops and pickup
- Monster data: optional `drops` table (`wind/content/drop_table_reader`, up to 8 lines, chance, count range).
  Slime, bat, mushroom and frog now drop materials and potions ("normal" rates; mushroom 5 % longsword).
- Ground items per map (`game::MapLoot`, 64 max, oldest removed; `game::LootStore` outside the field) survive
  travel, rest and respawn. `FieldLoot`: drops roll with their own dice and scatter 10–20 px; auto pickup within
  36 px after 0.6 s, all-or-nothing, each item only once; bag full → stays and warns once (again after 48 px away).
- Maps whose monsters drop unknown items do not open (`FieldItems::drops_known`, `MonsterDrops` test).
- Visuals: `LootView` (arc + bounce, bob, glint, rarity light at night, fly-in with `fx/item_pickup.json`),
  item icons `items/item_icons.bmp` (generator section), bottom-left notice line `LootToasts`.
- `RuneDropEvent` carries the monster index. App: `item_setup` (catalog, bag, loot store), test option
  `--fill-bag <item>`. `FieldState` delegates items to `FieldItems` (kept at 300 lines).
- 653 CTest tests.

### Phase 14a — item catalog and bag rules
- Item catalog `content/items/catalog.json` (schema 1): 회복 물약, 별빛 물약, 슬라임 젤리, 박쥐 날개, 버섯 가시,
  개구리 침샘, 롱소드. Loader `wind/content/item_catalog_loader` validates kinds, ranges, use/weapon fields and that
  weapon items point to a loadable weapon file.
- New shared module `items/`: `ItemDef`, `ItemStack`, `ItemCatalog` (find, file-order rank), `Inventory`
  (24 slots, stacking, all-or-nothing add/remove, `take_at`, `sort`).
- Nothing visible yet. 625 CTest tests.

### Phase 13c — cushion menu, level-up, runes on screen, three new monsters
- Cushion menu (`game::CushionMenu`, `LevelUpSheet`; `CushionMenuPanel`, `CushionMenuView`): opens after a rest,
  pauses the simulation, items 레벨업 / 마술 칸 (dimmed) / 저장 (dimmed) / 떠나기. Level-up screen with [−][+],
  derived-value preview, all-or-nothing confirm (refusal shakes the cost line).
- Level-up applies at once: `FieldState::refresh_hero_stats` → `PlayerMotion::raise_maximums`
  (`Health`/`Mana`/`Stamina::set_max`), new attack bonuses, `fx/level_up.json` pillar + gold light, "레벨 N" banner,
  HUD bars grow (`smooth_bar_max`).
- Runes: `RuneDropEvent` from `FieldCombat`, `RuneOrbs` fly into the hero, HUD counter (`RuneCounter`: "+N",
  rolling, red on loss), lost runes on the fallen screen (`HeroProgress::last_lost`).
- New monsters: 숲 박쥐 `bat`, 가시 버섯 `mushroom` (52×52 spike box around it), 침 뱉는 개구리 `frog`
  (`keep_away` retreat, ranged spit via `EnemyShots`). Monster data gains optional `keep_away`; monster attacks
  with `projectile` fire one shot instead of a contact hitbox. Forest: 3 bats, 2 mushrooms, 2 frogs; meadow: 2 frogs.
- New fx: `level_up`, `spit_splash`, `bat_burst`, `spore_burst`. Generator draws bat, mushroom and frog.
- Test-only option `--runes N`.
- Cleanups (no behavior change): `monster_senses`, `hero_strike`, `debug_boxes` split out;
  `combat::kBaseMagicPower` shared.
- 604 CTest tests.

### Phase 13b — cat-nip cushions
- Map entity `save_point` (no data file, optional `display_name`, walkable, id may not equal a spawn id; ids unique
  across `content/maps`, tested). Meadow cushion at (5, 10), forest cushion at (6, 11).
- Rest rules (`rest_rules`): within 24 px, not while a monster is engaged (`FieldCombat::monster_engaged`) or within
  3 s of a hit. `FieldRest` handles E: sit (`PlayerMotion::begin_rest` refills HP/MP/stamina, `resting` state, cannot
  be hit) or stand up; "too noisy" counter; rest trip request 0.6 s after sitting. `HeroRest` timeline
  (settle 0.25 s, sit, stretch 0.6 s). `PlayerMotion::seconds_since_hit`.
- New `Action::Interact` on E (also `--press e@N`).
- `TravelKind` (Exit, Respawn, Rest) replaces the respawn flag in `MapTravel`. Rest: 0.5 s fade, same map reloaded
  with the cushion id as spawn, hero starts sitting. `HeroProgress::rest_at`/`last_cushion`/`discovered`; respawn goes
  to the last cushion (`travel_targets`).
- Visuals: `CushionView` (withered/bloomed cushion, bloom pop + `fx/catnip_bloom.json` + lilac flash, mint rest light,
  hearts and "z"), hero clips `sit`/`curl`/`stretch` (new sprite row 4, clip `"row"` field), `RestHud`
  ("[E] 쉬기", "주변이 너무 소란스럽다"), discovery banner.
- Cleanups (no behavior change): travel moved from `ClientApp` into `FieldSession` (317 → 272 lines), exit watching
  moved from `FieldState` into `ExitWatcher`; generator draws the front head through shared functions (rows 0–3
  pixel-identical).
- 575 CTest tests.

### Phase 13a — growth rules (stats, runes, level cost)
- New SDL-free rules in `shared/…/wind/progression/`: `Stats` (five stats 1–60, start 10, level = sum − 49),
  `StatCurve` (points joined by lines, flat outside), `derive_stats` (the one place derived values are computed),
  `level_up_cost`/`cost_between` (`floor(a + b·(L−1) + c·(L−1)²)`), `RuneWallet` (cap 999,999,999,
  all-or-nothing spending, `lose_half`).
- New data `content/progression/stat_curves.json`, `levels.json` and loader `wind/content/progression_loader`;
  the client will not start without them.
- Monster data: required `rune_reward` (green slime 12).
- `game::HeroProgress` (owned by `ClientApp`, survives travel and respawn): stats, runes, `derived`, `preview`,
  `cost_to`, all-or-nothing `try_raise`, `earn`, `fall`. `hero_tuning` turns derived values into the hero's
  `Health`/`Mana`/`Stamina` maximums.
- `FieldCombat`: `set_hero_stats` (strength/intelligence bonus replace the fixed 0), `runes_earned` (once per
  monster, on the step it falls). The field adds runes and halves them when the hero falls.
- `field_state.cpp` kept under 300 lines by collapsing four one-line loops (no behavior change).
- 545 CTest tests.

### Phase 12c — respawn
- `RespawnTrigger`: respawn on Enter or 2.5 s after the fallen screen is fully shown; retries if still down.
- Respawn goes through `MapTravel` (`TravelOptions{respawn, fade_seconds}`): slow 0.8 s fade out and in, current
  map at its `default` spawn, fresh field (full HP/MP/stamina, monsters back). `EnterMap` gets a `respawn` flag.
- `ScreenFade::fade_out(style, seconds)`: per-trip length reused by the next `fade_in`.
- `HeroVitals` (HP, MP, stamina, exhausted) carried into the new field on normal exits
  (`PlayerMotion::vitals`/`restore`, `Health`/`Mana`/`Stamina::restore`), closing the heal-by-travel hole.
- A dead hero no longer triggers exits. Fallen-screen hint: "Enter: 바로 부활".
- Build fix: `scripts/dev_environment.ps1` sets `VSLANG=1033` so Ninja's `/showIncludes` prefix matches and
  header dependencies are recorded (before, every object had 0 deps and header edits left stale objects).
- 503 CTest tests.

### Phase 12b — hero falls
- HP floor is now 0 (`HealthTuning::floor` default 0, `Health::empty`). `PlayerMotion::dead()`; state `dead`
  wins over `hit`. While dead: no actions, no movement, no stamina/MP regen, cannot be hit; the fatal hit's
  knockback still finishes.
- `FieldCombat`: monsters see no hero once it is dead (they give up and go home); the fallen body is not
  pushed; `HeroHitEvent::fatal` and `FieldCombat::hero_fell()`.
- `SlowMotion` (0.3× → 1× over 1.5 s, `InQuad`) and `SimTimeScale` (hitstop × slow motion) replace the
  field's bare `HitStop` member.
- Presentation: `DeathFx` (grayscale 1.5 s, lying 0.35 s), lying pose in `PlayerSprite::queue` (rotate 90°,
  drop 14 px), world-only grayscale via CPU readback (`Renderer::apply_desaturation`, `frame_readback`,
  `desaturate_rgba`), "쓰러졌다" screen (`FallenScreen`, band at 68 % height).
- Temporary (12b only): Enter on the fallen screen reloads the current map at `default`.
- `renderer.cpp`: screenshot saving moved to `frame_readback`; screen textures made by one helper.
- 495 CTest tests.

### Phase 12a — HUD HP bar
- HUD HP bar (delayed bar, red `#d64840`, cream trail, never fades) on the top row; the bars now go HP · MP ·
  stamina from the top (spec 13.2). The stamina bar moved from y = 12 to y = 30.
- `game/ui/hud_bar_layout` (`hud_bar_y`, `hud_bar_inner_width`): one place for row positions and the
  max × 0.8 px length rule (clamped 8–200, whole pixels, safe for NaN). Stamina length now also follows its max.
- `FieldUi` draws all three bars with one `draw_bar` helper; `HudInfo` gains `hp`, `hp_max`, `stamina_max`;
  `FieldState::health()` exposes the hero HP to the HUD.
- 471 CTest tests.

### Phase 11d — hitting and defeating slimes
- `resolve_swing` is now one template shared by dummies and monsters; the sword and star shards hit monsters
  (shards: first target, dummies first). Monster target ids follow the dummies'.
- `Monster`: HP, `take_damage`, `push`, states `hurt` and `dead`, `gone` after 0.5 s. Real knockback with wall
  sliding over `stagger_seconds`. A hit cancels a windup, does not stop a lunge, and otherwise staggers; afterwards
  the monster chases (aggro on hit) or returns. Dead monsters skip AI, hits and body pushing.
- Data: monster `stagger_seconds` (0–2) and optional `death_fx`; `content/fx/slime_burst.json` (pale mint → green).
  `FieldEffects::monster_fx` and `load_monster_effects`. `FieldCombat::vanished()` events burst the effect.
- Presentation: monster hit flash, HP bar (enemy bar drawing moved to shared `queue_enemy_bar`), hurt recoil,
  death melt with white blink, vanish burst. F3 last hit shows a monster's HP and "(dead)".
- Respawn on map re-entry (fresh field) and the per-step input replay test (spec 17.2).
- The slime-hits-hero test now derives its expected damage from the data (the developer set `attack_power` 40).
- 467 CTest tests. Phase 11 complete.

### Phase 11c — the hero gets hit
- `Health` (max 100; temporary floor 1 until death in phase 12) and `HitReaction` (0.3 s stagger, 0.6 s
  invulnerability, knockback slowing to 0 over the stagger: 160 px/s → 24 px). `PlayerMotion::take_hit` cancels
  attack, cast and dodge momentum; state `hit` blocks every action; knockback moves the feet with wall sliding
  (`Mover::shove`, `Mover::halt`).
- `FieldCombat` resolves monster lunges against the hero hurtbox (once per lunge via `Monster::claim_hit`, skipped
  while invulnerable) and records `HeroHitEvent`s; `strongest_hitstop` feeds hitstop for both sides.
- Dodge invulnerability (first 0.16 s) now protects from hits (pulled in from phase 12).
- Bodies push apart (spec 7.3): `separate_bodies` on feet circles, hero 1 : monster 3, 120 px/s per pair.
  Fixes the 11b slime-on-top-of-hero issue.
- Presentation: red screen-edge vignette (`HurtVignette`, new `Renderer::create_vignette_texture`), invulnerability
  blink (`hero_blink_alpha`, `PlayerSprite::queue` alpha), shake and hitstop from the attack data. No damage number
  over the hero (agreed). F3 shows `hp 96/100`.
- 452 CTest tests.

### Phase 11b — slimes notice, chase, telegraph and lunge
- `Monster` state machine: idle / wander → notice ("!", `notice_seconds`) → chase → windup (direction locked) →
  attack (lunge) → recover → chase or return. Gives up when the monster is over `leash_range` from home or the hero
  is over `leash_range` from it; while returning it notices again only inside its territory (leash − attack range).
  `FieldCombat` passes the hero's feet each step. Walking helpers split into `monster_moves` (`step_toward`,
  `step_along`).
- Data: attack field `lunge` (0–256 px over `active`); monster fields `notice_seconds` and `attacks` (1–6 files,
  loaded through `AttackSource`, now in `attack_loader.hpp`); new rule `wander.radius + detect_range ≤ leash_range`.
  `content/attacks/slime_hop.json` (0.6 s windup, 40 px lunge in 0.25 s, 0.7 s recovery); slime `attack_range` 40.
- Presentation: "!" mark, notice hop, crouch frame with growing squash and late shiver, red ground telegraph along
  the locked lunge path plus a red light so it stays visible at night, lunge arc, landing splat, F4 attack hitbox.
  No body flash (agreed). F3 shows the busiest monster state (`mobs 2 (chase)`).
- Replay test: same seed + same hero path → same positions and states, attacks included.
- 430 CTest tests. The lunge does not hurt the hero yet (11c).

### Phase 11a — monster data, idle and wander
- Phase 11 split into 11a–11d (spec 19). The hero's hit reaction (stagger, i-frame blink, red vignette, real
  knockback) moves from phase 12 into 11c.
- Monster data `content/monsters/slime_green.json` and validated `monster_loader` (ranges; attack ≤ detect ≤ leash;
  wander radius ≤ leash; pause `[min, max]`). `HurtboxShape` and `SpriteStrip` moved to their own headers and read by
  shared `body_readers` (dummy and monster).
- Map entity type `monster` (does not block its tile). Every entity must now stand on a walkable tile.
- `Monster` (client `game/monsters`): home, idle ↔ wander inside a radius, wall sliding, gives up after 0.5 s stuck,
  frozen by hitstop. `FieldCombat` owns monsters and a separate seeded monster dice stream. A broken monster file
  drops only that monster.
- Presentation: `MonsterView` + `slime_pose` (breathing, distance-locked hops with squash/stretch, shrinking shadow,
  F4 hurtbox and feet box). Generated slime art (normal + windup frame). Two slimes in the test meadow.
- F3 combat line shows `mobs N (M walk)`.
- 415 CTest tests.

### Phase 10b — hit feel (presentation)
- `FieldCombatFx` gathers the combat views (dummies, slash, spell) and turns each hit into: white additive flash
  (0.08 s), screen shake (`ScreenShake`, trauma² × 6 px on a drawing copy of the camera), hit sparks
  (`fx/hit_spark.json`, twice on crits) and damage numbers (`DamageNumbers`; crits bold gold with "!").
  `field_state.cpp` 299 → 290 lines.
- Accessibility options `--shake 0-1`, `--flash 0-1` (`FeelSettings`); 0 turns them off.
- 392 CTest tests. Phase 10 complete.

### Phase 10a — hitstop, knockback, crits (simulation)
- `HitStop`: a landed hit freezes the field simulation for the attack's `hitstop`; it reaches the simulation only as
  `time_scale` (`sim_dt = step × scale`). Longer freeze wins, capped at 0.5 s.
- `KnockSway`: training dummies sway up to 8 px toward the hit on a damped spring; the hurtbox follows, the tile stays.
- Crits: 5 % + weapon `crit_bonus`, × 1.5, rolled by the seeded `CombatRandom` (splitmix64). F3 marks crits with `!`.
- `HitEvent` now carries critical, direction, knockback, hitstop and shake for 10b. Spells gain optional `knockback`,
  `hitstop`, `shake` (star shard 40 / 0.03 / 0.05).
- 381 CTest tests.

### Phase 9e — casting the star shard
- L / C cast (`Action::Cast`, keys L and C, scriptable `--press l@N`). `SpellCaster` times the cast; `PlayerMotion`
  pays MP up front (all or nothing, refused casts counted for the HUD), locks the direction, walks at 0.4× while
  casting and blocks attack / dodge / run.
- `Projectile`: flies in sub-steps of half its size, checks target → wall → range, ignores tiles blocked only by
  entities. `FieldCombat` spawns shards on release and resolves hits (first target only). `magic_attack_power`.
- Presentation: `SpellView` (hand glow, twinkling halo + core, `fx/star_trail.json`, `fx/star_burst.json`, a light per
  shard via `FieldLighting::set_moving_lights`, purple F4 box), MP bar red blink when a cast is refused, F3 `mp` and
  `shards`, key help shows L.
- Behaviour-preserving split of `field_state.cpp` (305 → 293 lines): `FieldCamera`, `log_field_entry`,
  `queue_shadow` (also used by `CombatView`). Phase 9 complete.
- 362 CTest tests.

### Phase 9d — MP and spell data
- `Mana` (max 50, +2/s, all-or-nothing `try_spend`), owned by `PlayerMotion`; HUD MP bar under the stamina bar
  (0.8 px per point, sky blue `#5fa3d0`, delayed trail).
- `shared/combat`: `Spell` (projectile / melee / beam, MP per cast or per second, optional fx, sfx, light) and
  `ProjectileData`; `AttackData` gains optional `projectile`.
- Validated `spell_loader` (exactly one MP field, exactly one motion, per-second MP only on beams). Hitbox and
  projectile parsing moved to shared `combat_readers` (used by attacks and spells).
- Star shard data `content/spells/star_shard.json` (6 MP, 0.25 s cast, power 1.0, 360 px/s, 240 px, 6×6).
- Phase 9 split into 9a–9e; casting and flying shards move to 9e.
- 333 CTest tests.

### Phase 9c — training dummy and hits
- Map `entities` (optional): `training_dummy` with id, tile and data file; validated (known type, unique id, inside
  the map, not on a spawn/exit/other entity, on a walkable tile). A dummy blocks its tile.
- Dummy data `content/props/training_dummy.json` (HP 100, defense 0, hurtbox, 1.5 s recovery, sprite) and loader.
- `TrainingDummy` (HP, knockdown, stand up with full HP), `resolve_swing` (hitbox ∩ hurtbox, once per swing,
  `compute_damage`), `FieldCombat` (field dummies, one check per fixed step). Longsword combo hits 14 → 15 → 21.
- Presentation: generated dummy art (standing / knocked down), shadow, delayed HP bar above the head (hidden while
  full), white additive slash arc that sweeps over the hit window, F4 hitbox (red) and hurtboxes (yellow), F3 combat line.
- Two dummies in the test meadow. `map_checks` split out of `map_loader.cpp` (325 → 268 lines); `engine::tile_feet`
  shared by spawns and dummies; `DelayedBar` gains `start_hidden`.
- `AGENT.md` records repeated tool mistakes (CLAUDE.md rule 9).
- 313 CTest tests.

### Phase 9b — attack runner, combo and state table
- `AttackRunner`: windup → active → recovery, cancel window, combo order (1 → 2 → 3, then back to 1), one hit per
  target per swing. `place_hitbox` turns the right-facing hitbox into a rect for any facing.
- `CharacterState` and `can_transition` (spec 8.5 table). `PlayerMotion` uses it: attack via the input buffer,
  14 stamina per swing (allowed while above 0, can empty it), legs stop while attacking, dodge cancels only in the window.
- J / Z attack key; the field loads the longsword (bare hands if it fails). F3 shows `attacking N`.
- 286 CTest tests.

### Phase 9a — attack and weapon data, damage
- `shared/combat`: `AttackData` (windup / active / recovery, cancel window, hitbox, power, knockback, hitstop, shake,
  optional mp_cost, fx, sfx, next_combo), `Weapon`, pure `compute_damage` and `physical_attack_power` (spec 9.3, 8.2).
- Validated loaders `attack_loader` and `weapon_loader`; a weapon loads its combo attacks and checks their order.
- Longsword data: `content/weapons/longsword.json` and three attacks (`content/attacks/longsword_1..3.json`).
- 261 CTest tests.

### Phase 8 — text, UI and stamina
- SDL3_ttf `release-3.2.2` (static, vendored FreeType 2.13.2 only) and the Galmuri11 Korean pixel font
  (v2.40.4, OFL 1.1, regular + bold) at 12 px with mono hinting. Licences and the FreeType credit line in DEPENDENCIES.md.
- `TextRenderer` (SDL_ttf, cached text), SDL-free `utf8` helpers and `layout_text`: wrap at spaces, break long words
  by glyph, align, clip with `...`; clipped UI text is counted on F3 and logged once.
- UI: theme file `content/ui/theme.json` with loader, generated 9-slice frames (`content/ui/ui_frames.bmp`),
  `nine_slice`, `FocusList`, `UiPainter`; F7 UI test panel (buttons with focus, blocks game input, Esc closes it).
- Area name banner on map entry; maps now have Korean display names (시험 초원 / 시험 동굴 / 시험 숲).
  The "cannot enter" travel notice is now Korean.
- Stamina (spec 7.2.1): `Stamina`, `PlayerMotion`; Shift run at 165 px/s (25/s), dodge costs 25, 0.6 s regen delay,
  30/s regen, exhaustion until 25. HUD stamina bar with delayed trail, auto-dim when full, red blink when exhausted.
- `PlayerSprite` split out of `field_state.cpp` (364 → 316 lines); `ui_resources` and `transition_view` split out of
  `client_app.cpp`. F3 panel now starts hidden (HUD is in that corner) and shows stamina and UI text stats;
  its help is two lines so it fits 640 px. Key names table completed.
- Test option `--hold key@from-to`; `--press` accepts f7, shift, enter, esc.
- 240 CTest tests.

### Phase 7 — living world and region travel
- Tileset `animation` (frames + seconds per frame) and `sway` (pixels + period). Water shimmers (4 → 14 → 15 → 14),
  flowers lean (9 ↔ 16), tree canopies and tall grass sway 1 px in a wave of wind. Neighbouring cells are staggered.
- Exit `transition`: `fade` (default) or `iris` (a pixel-exact circle closing on the hero, opening on her in the new map).
  Meadow ↔ cave uses iris.
- New test forest (36×24): forest floor, tall grass, mushrooms, dark trees, a shimmering stream, bush border,
  falling leaves, foggy weather table. Reached from the right end of the meadow path (fade).
- `MapTravel` (SDL-free) runs cover → enter → uncover. A bad exit target keeps the current map, logs the reason and
  shows a red notice for 4 s. Tests cover the bad target and follow every shipped exit.
- Tileset parsing moved to `tileset_loader` (map_loader.cpp 360 → 307 lines); `JsonReader::schema_version`.
  `load_field_assets` moved into `wind_game_core` so it can be tested. Test key helpers moved to `scripted_input`.
- 202 CTest tests.

### Fix: F6 seemed to do nothing
- F6 used the table's 5 s fade out + 5 s fade in, so from clear nothing visible happened for 5 s.
  F6 now fades 0.4 s each way; natural weather changes keep the table's slower fade.
- F3 shows a change in progress (`clear -> rain`); the log records each F6 change (or says the map has no weather).
- Test option `--press <key>@<frame>` taps a key at a frame. Verified clear → rain → snow on screen.
- 182 CTest tests.

### Phase 6 — time and weather
- Game clock (60 real s = 1 game hour, starts 09:00) owned by the game loop, so time continues across maps. F5 skips 3 hours.
- Day cycle files (`content/time/`): colour + night keys blended over the day, wrapping past midnight.
- Weather tables (`content/weather/`): weighted states with durations, effects, tint and fog; 5 s fades between states.
  F6 next weather. The meadow has clear, rain (streaks + splashes), snow and fog.
- `FieldAtmosphere`: outdoor ambient = time colour × weather tint; night effects (fireflies) scale with night.
  Indoor maps with a fixed `ambient_light` ignore time and weather.
- Lanterns (tile 13) with `night_only` lights along the meadow path.
- New particle shape `streak`; emitter `rate_scale`; `Glow` draw layer after lighting for additive particles.
- Shared `JsonReader::range`, `color`, `content_path` replace copies in three loaders. Effect `rate` cap 500 → 2000.
- `--time`, `--weather` options. Field loading moved to `field_assets`.
- 181 CTest tests.

### Way into the test cave (early part of phase 7)
- Map `exits` (area in tiles, `to_map`, `to_spawn`) with validation, including "at least one walkable tile".
- Walking onto an exit fades to black, loads the target map at the named spawn, and fades back in
  (`ScreenFade`, 0.35 s each way). If the target cannot load, the hero stays and the error is logged.
- Exits arm only after stepping off exit tiles, so arriving next to one never bounces back.
- Meadow: cave mouth (new tile 12) at the left end of the dirt path; cave: arch exit back on its left wall.
- `FieldState::create` takes a spawn id; each field frees its generated textures when replaced.
- Test option `--auto-move <dir>`; verified meadow → cave → meadow with screenshots.
- 153 CTest tests.

### Phase 5 — lighting
- Light map pass on the SDL renderer: ambient colour, lights added (`ADD`), then multiplied over the frame (`MOD`).
  Foreground and debug layers draw after it. Decision: ADR 0008.
- Engine `light` module: `Light`, flicker and pulse animation, `queue_lights` (off-screen cull, 64 per frame cap).
- Map `ambience` gains `ambient_light`, `player_light` and `lights` (with optional `flicker`, `pulse`, `fx`);
  parsed by the new `ambience_loader`. Colour parsing moved to shared `hex_color`.
- `FieldLighting`: map lights, a light that follows the hero, ember sparks at torches.
- Content: torch tile (11), `fx/torch_embers.json`, test cave map `maps/test_cave.json`.
- F3 shows light counts; `--light-stress N`: 42 lights (37 drawn) at 60.0 FPS.
- Refactors for the 300-line rule: `surface_painter` (procedural textures), `field_effects` (effect loading),
  shared `log_content_errors`.
- 147 CTest tests.

### Phase 4 — particle system
- Particle effects are data: `content/fx/*.json` with validation (file + field path errors). Fields: shape, blend,
  lifetime/speed/size ranges, direction, spread, gravity, drag, spawn radius, colour gradient, fade in/out,
  wobble, burst, rate.
- Engine: `ParticleEffect` + loader, `ParticleRandom`, `make_particle`/`emit_burst`, continuous `ParticleEmitter`,
  colour/fade/wobble drawing with `soft` and `pixel` shapes and per-particle blend mode.
- Dust now uses `fx/dust_walk.json` and `fx/dust_dodge.json`. Broken effect files are logged and skipped.
- Maps can list `ambience.ambient_fx`; the test meadow has drifting petals and fireflies (`WorldFx` layer, above canopies).
- `JsonReader::number` (decimals) and `JsonReader::raw`; `Renderer::create_solid_texture`.
- `--fx-stress N`: 2039 particles measured at 60.0 FPS (VSync), 1654 draw calls, 0 dropped.
- 131 CTest tests.

### Hero redesign
- The hero test sprite is now a silver-haired girl with cat ears and long straight hair: navy dress, violet eyes,
  1 px dark outline, hair tips sway while walking. Right-facing frames mirror the left-facing ones.
- Only `content/sprites/test_hero.bmp` changed; tiles and the test map regenerate byte-identical.
- F3 panel help line mentions F12.

### Phase 3 — rendering foundation
- The frame is drawn into a 640×360 frame target, then scaled to the window. Verified pixel-identical
  to direct drawing outside the F3 panel.
- `SpriteDraw::tint` (colour multiply + opacity, replaces `alpha`) and `SpriteDraw::blend` (`Normal`, `Add`, `Multiply`).
- Tween library: `Ease` curves (`linear`, quad, cubic, `out_back`, `out_elastic`) and `Tween`.
- Screenshots: F12 or `--screenshot-at N` (repeatable), `--screenshot-dir`; default `%APPDATA%\ProjectWIND\screenshots`;
  640×360 BMP; white flash and label afterwards.
- `SdlPlatform::user_data_dir()`.
- `docs/VISUALS.md`: 32-colour palette draft, blend modes, screenshot feedback.
- 105 CTest tests.

### Spec 2.1 — finer phase plan
- Spec section 19 now has 21 phases (0–20) with a summary table; phases 0–2 stay complete.
- Spec section 22 replaced by one common prompt plus per-phase cautions.
- Phase references updated in GAMEPLAY, VISUALS, ENGINE, ADR 0007.

### Phase 2 — cleanup and free movement
- Removed the game server, ENet, `run_server.ps1`, and server tests (single-player, ADR 0007).
- Split files to one class per file pair: `ErrorList`/`LoadResult`/`JsonReader`/`json_file`,
  `AnimationClip`/`SpriteSheet`/`Animator`, `Action`/`InputBindings`/`MovementIntent`. Tests split to match.
- Free 8-way movement (`Mover`): acceleration, deceleration, normalized diagonals, float positions.
- Feet-box tile collision (`move_and_slide`): 1 px sub-steps, wall sliding, 6 px corner assist, map edge blocks.
- Dodge roll (Space/K/X): 280 px/s for 0.2 s, 0.3 s cooldown, early invulnerability flag; 0.15 s input buffer.
- Simulation/presentation split: input → fixed 60 Hz steps → per-frame effects; drawing interpolates between steps.
- Effects: feet shadow, walking dust and dodge dust burst (`ParticlePool`, 512 cap), dodge afterimages,
  camera look-ahead, walk animation speed follows movement speed.
- Debug overlay: feet position, state, speed, particle count/drops; F4 also shows the feet box.
- `Shadows` draw layer; `Renderer::create_soft_ellipse_texture`; empty source rect draws the whole texture.
- New docs: `docs/GAMEPLAY.md` (movement rules), `docs/VISUALS.md` (effect values).
- 94 CTest tests.

### Direction change — single-player action RPG (spec 2.0)
- `docs/MASTER_SPEC.md` rewritten: single player, no server/network/accounts/database,
  free 8-direction movement, real-time action combat, visuals (lighting, particles,
  day/night, weather, game feel, transitions) as a first-class goal, local JSON saves.
- New phase plan (spec section 19): phases 2–8. Phases 0–1 stay complete.
- `CLAUDE.md` updated to match. ADR 0007 added; ADR 0004 superseded; ADR 0001 ENet parts superseded.
- No code changed yet. Server and ENet removal is the first task of phase 2.
- Added the class-per-file module rules (spec 2.4, CLAUDE.md).

### Phase 1 — minimal engine
- Client frame loop in spec order with a fixed 60 Hz update step (0.25 s / 5-step catch-up cap).
- 640×360 logical resolution, integer scaling, nearest-neighbour textures, pixel-snapped camera.
- Engine modules: `Camera2D` (follow, bounds clamp), `InputState` (held/pressed/released, UI capture),
  data-driven sprite animation, sorted `RenderQueue` (layer → feet y → insertion), visible-tile culling.
- `Renderer` wraps SDL3 (sprites, rects, debug text, BMP textures with magenta colour key).
- `ResourceManager`: content-root-confined paths, cache, placeholder texture on failure, stats.
- Shared map/tileset model and JSON validation with file + field-path errors (`wind/content`, `wind/world`).
- Local tile movement (`GridMover`), key bindings (arrows/WASD, F3 debug, F4 collision, Esc quit).
- Debug overlay: FPS, frame time, map/tile/facing, draw calls, culled, textures, cache hits, load failures.
- Test content generator (`tools/test_content`) and a 40×30 test map with original placeholder art.
- New dependency: nlohmann/json 3.12.0. Client options `--content-dir`, `--map`.
- 79 CTest tests.

### Phase 0 — environment and repository
- CMake (C++20) project with `windows-debug` / `windows-release` presets (MSVC + Ninja).
- Dependencies pinned via FetchContent: SDL3 3.4.18, ENet 1.3.18, spdlog 1.15.3, GoogleTest 1.17.0.
- `shared`: `wind::log` logging interface, CLI helpers, generated version header.
- `server`: fixed-rate tick loop (20 Hz default), ENet initialization, Ctrl+C shutdown, `--max-ticks`.
- `client`: SDL3 window and renderer that clears each frame; `--max-frames`.
- 20 CTest tests, including a server start/stop smoke test.
- Build, test, and run scripts in `scripts/`; build guide in `docs/BUILD.md`.
