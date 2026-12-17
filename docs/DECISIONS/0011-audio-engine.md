# 0011 — Audio engine on SDL3 audio streams, WAV only, sound catalog ids

- Status: accepted (phase 17c), extended in phase 17d
- Date: 2026-12-12
- Spec reference: master spec 5.9, 13.3, 19 (phase 17), open question "오디오 형식"
- Requested by: the developer (choices made in chat before 17c)

## Decision

1. **Our own mixer rules on plain SDL3 audio.** One SDL audio device; 16 effect "voices" and 2 music "decks", each an `SDL_AudioStream` bound to the device, so SDL sums them. Our code decides which voice plays what (`VoicePool`), the pitch (`SDL_SetAudioStreamFrequencyRatio`), the loudness (`SDL_SetAudioStreamGain`) and the music crossfade (`MusicFader`). No SDL3_mixer.
2. **WAV only** for now (spec 5.9 "첫 형식은 WAV"). Loaded with `SDL_LoadWAV`, kept in memory, any PCM format SDL reads; the stream converts to the device format. A compressed format needs a new decision and a decoder dependency.
3. **Sound catalog with ids.** `content/audio/sounds.json` lists every effect (id, file, volume, max voices, pitch jitter) and music track (id, file, volume). Game data refers to ids, not file paths, so tuning lives in one data file. The attack example in the master spec now uses `"sfx": "sword_hit"`.
4. **Test sounds are synthesized** by `tools/test_content/generate_test_audio.ps1` (waveforms computed in code, no recordings), so there is no licence question. Real sounds may replace them later.
5. **Audio never stops the game.** No device, a bad catalog or a bad WAV logs a warning and the game runs silent (or without that one sound). `--no-audio` skips the device for quiet test runs.

## Why

- The project builds its engine systems itself; SDL3's stream API already does format conversion, resampling and summing, so the remaining rules are small and testable without SDL.
- SDL3_mixer would be a new dependency for features we only partly need.
- Ids keep data files stable when a sound file is renamed and keep volume/limit/jitter tuning out of gameplay data.

## Alternatives considered

- SDL3_mixer (more features, new dependency, API still moving). Not chosen.
- Ogg/MP3 through a decoder library (smaller files). Postponed: the test music is about 1.7 MB in total as 22 kHz mono WAV.
- File paths directly in game data, as the first spec example did. Not chosen (tuning would be repeated in every file).

## Phase 17d additions (2026-12-17)

- **One sound id rule** for every data file: `wind/content/sound_id` (`a-z`, `0-9`, `_`, 1–32 chars), shared by the catalog loader and the attack, spell, tileset and map loaders. Ids that are well formed but missing from the catalog are not a load error (the catalog lives in the client); `SdlAudio` warns once, and a repository test checks the shipped data.
- **Data names the sounds:** attack/spell `sfx` (swing or release) and `hit_sfx` (hit), tileset `footstep`, map `ambience.music`. Events with no data file of their own use named ids in `game/presentation/field_sounds.hpp`: `dodge`, `hero_hurt`, `hit_crit`, `monster_vanish`.
- **The game layer only lists ids.** `FieldSounds` (no SDL) collects ids from simulation events; the app's `FieldAudio` plays them and follows the map's music. This keeps SDL out of `game` and keeps sounds out of the simulation results.
