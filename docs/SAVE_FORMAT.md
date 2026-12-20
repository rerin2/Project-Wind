# 저장 파일 형식 (SAVE_FORMAT)

명세 12장(저장·불러오기)의 정확한 형식이에요. 형식을 바꾸면 이 문서, `schema_version`, 변환 함수, 테스트를 함께 바꿔요.

- 지금 버전: **`schema_version` 3** (18c, 2026-12-17: `quests` 더함. 버전 2는 17a, 2026-12-07: `hero.name` 더함. 버전 1은 16a, 2026-11-24)
- 코드: `shared/include/wind/save/` (`SaveData` 모양, 읽기·쓰기, 버전 변환, 슬롯 파일). SDL과 게임 화면을 몰라요.

## 1. 파일 위치와 이름

저장 폴더는 `%APPDATA%\ProjectWIND\saves\` 예요(앱이 `SDL_GetPrefPath`로 정해서 `SaveSlots`에 넘겨요).
파일 이름은 코드가 슬롯 번호로만 만들어요(밖에서 받은 이름을 쓰지 않으니 폴더 밖으로 나갈 수 없어요).

| 파일 | 뜻 |
|---|---|
| `slot_<n>.json` | 슬롯 n(1~3)의 본 저장. 쿠션에서 쉬기·쿠션 메뉴 "저장"·쓰러진 직후 |
| `slot_<n>.auto.json` | 슬롯 n의 자동 저장. 쓰러진 직후·지역 전환 (슬롯마다 하나, 2026-11-24 개발자와 정함) |
| `<위 파일>.bak` | 바로 전 저장본 하나 (올바르게 읽히던 것만) |
| `<위 파일>.tmp` | 쓰는 중인 임시 파일. 남아 있어도 읽지 않고, 다음 저장이 덮어써요 |
| `<위 파일>.corrupt` | 손상되어 옆으로 치운 파일 (새로 시작할 때, 지우지 않고 보관) |

불러올 때 본 저장과 자동 저장 중 `saved_at`이 더 늦은 것을 써요(같으면 본 저장, `SavePicker`, 16b).
슬롯은 `--slot N`(기본 1), 폴더는 `--save-dir`(시험 실행은 스크래치 폴더), `--new-game`은 있는 저장을 무시하고 새로 시작해요(첫 저장 때 옛 저장이 `.bak`이 돼요).
17a부터 옵션 없이 켜면 타이틀에서 슬롯을 고르고, `--continue`는 타이틀 없이 `--slot`을 이어 해요.
새 게임(타이틀이든 `--new-game`이든)은 시작하자마자 **본 저장을 한 번 써요**(이름·시작 자리). 그래서 옛 본 저장은 `.bak`이 되고, 그 슬롯의 손상 파일은 `.corrupt`로 치워요.
알려진 한계: 옛 **자동** 저장이 올바르면 그대로 남지만, 새 본 저장이 더 늦어서 불러오지 않아요.

## 2. 안전한 쓰기 (명세 12.2)

`SaveSlots::write`의 순서:

1. 저장 폴더가 없으면 만들어요.
2. 지금 파일이 **올바르게 읽히면** 그 내용을 `.bak`으로 복사해요(원자적 쓰기로).
   손상된 파일은 `.bak`으로 옮기지 않아요. 그래야 좋은 백업이 손상본으로 덮이지 않아요.
3. 새 내용을 `.tmp`에 다 쓰고 닫은 뒤, 쓰기가 성공했는지 확인해요.
4. `.tmp`의 이름을 본 파일 이름으로 바꿔 덮어써요(Windows `MoveFileEx` 교체, 같은 폴더 안이라 한 번에 바뀌어요).

어느 단계에서 꺼져도 본 파일은 "이전 저장" 아니면 "새 저장" 하나예요. 반쯤 쓴 내용은 `.tmp`에만 있어요.
알려진 한계: 디스크 캐시를 강제로 비우지는(`FlushFileBuffers`) 않아서, 프로그램이 아니라 **전원**이 꺼지면 운영체제에 따라 마지막 저장이 빠질 수 있어요(이전 저장은 `.bak`에 남아요).

## 3. 읽기와 검사

`SaveSlots::read` 순서: 크기(최대 **4 MB**) → JSON 해석 → 버전 확인·변환 → 칸 검사. 어디서 실패해도 크래시하지 않고 결과로 알려요.

| 결과 (`SaveStatus`) | 뜻 | 게임이 할 일 (16b) |
|---|---|---|
| `Ok` | 읽음 | 불러오기 |
| `Missing` | 파일 없음 | 새 게임 |
| `Corrupt` | JSON이 아니거나, 칸이 틀렸거나, 너무 큼, **또는 콘텐츠와 안 맞음**(아래) | 확인 창: "Enter 백업 불러오기 / Esc 새로 시작" (쓸 만한 백업이 없으면 "Enter 새로 시작"만) |
| `TooNew` | 모르는 미래 버전 | 확인 창 "더 새로운 버전의 저장이다 · Enter 게임 끄기". 읽지도 덮어쓰지도 않음 |

본 파일이 `Ok`가 아니면 `.bak`도 읽어 보고 그 결과를 함께 알려 줘요(`SlotRead::backup`, `read_backup`).
`restore_backup`은 `.bak`을 본 파일로 원자적으로 복사하고, `set_aside`는 손상본을 `.corrupt`로 옮겨요.

`SaveSlots`의 검사는 **모양과 범위**만 봐요(콘텐츠를 모르는 `shared`). 게임은 그다음 **옛 저장 맞추기**(`repair_save`, 4.1절)를 하고, 맞춘 내용을 `check_save_content`로 콘텐츠와 맞는지 봐요(16b, 개발자와 정함: 안 맞으면 손상):
아이템이 도감에 있고 개수 ≤ 한 칸 상한, 장비는 맞는 칸(무기는 무기 데이터가 있음), 단축 칸은 쓸 수 있는 아이템, 배운 마술 파일이 읽히고 칸의 마술은 요구 지능 이상, 퀘스트가 목록에 있고 목표 수가 같음(18c), 위치·흔적·쿠션·바닥 아이템의 맵이 읽히고 위치는 걸을 수 있는 칸, 마지막 쿠션이 그 맵에 있음. 찾은 쿠션 목록의 id는 확인하지 않아요(피어난 모습 표시에만 쓰여요).

시작할 때 순서(`SavePicker`, `choose_start`): 두 파일을 맞추고 확인 → 미래 버전이 있으면 끄기 → 손상이 있으면 확인 창 →
"백업 불러오기"는 손상 파일마다 손상본을 `.corrupt`로 치우고 쓸 만한 백업(모양·콘텐츠 모두 맞음)으로 되살림, "새로 시작"은 손상본만 치움 → 다시 확인 → 올바른 파일 중 새것을 불러오거나 없으면 새 게임.
"새로 시작"이어도 올바른 다른 파일(예: 자동 저장)은 남아 있어 그것을 불러와요.

## 4. 버전 변환

- 최상위 `schema_version`(정수)을 먼저 읽어요. 없거나 1보다 작으면 `Corrupt`, 지금보다 크면 `TooNew`.
- 지금보다 작으면 변환 단계를 차례로 돌려요. 단계 i는 버전 i → i+1 하나만 바꾸는 함수예요(`save_migration.cpp`의 표).
  한 단계가 실패하면 `Corrupt`예요. 단계마다 테스트를 하나씩 둬요.
- 지금 버전 = 1 + 변환 단계 수. 단계 표(변환 틀은 테스트용 가짜 단계로도 시험해요):

| 단계 | 바뀌는 것 | 테스트 |
|---|---|---|
| 1 → 2 (17a) | `hero`가 객체이고 `name`이 없으면 기본 이름 `"나비"`를 넣어요. `hero`가 없거나 객체가 아니면 그대로 두고 읽기 검사가 손상으로 알려요 | `SaveMigration.VersionOneGetsTheDefaultHeroName`·`VersionOneWithoutHeroIsLeftForTheReader`, `SaveSlots.VersionOneFileLoadsWithTheDefaultName` |
| 2 → 3 (18c) | `quests`가 없으면 빈 목록을 넣어요(아직 아무 퀘스트도 안 받음) | `SaveMigration.VersionTwoGetsAnEmptyQuestList` |

- 변환은 메모리 안에서만 해요. 파일은 다음 저장 때 새 버전으로 써져요.

### 4.1 옛 저장을 바뀐 콘텐츠에 맞추기

버전 변환은 저장 파일의 **모양**이 바뀔 때, 이 절은 **콘텐츠**(아이템·마술·쿠션·퀘스트·맵)가 바뀔 때 써요. 저장 버전은 올리지 않아요.
`repair_save`(`client/src/game/save/`)가 확인 전에 차례로 하는 일이에요. 고친 일은 로그에 `Save slot N adjusted: ...`로 남아요.

1. **이름**: `content/save_aliases.json`의 표대로 옛 이름을 새 이름으로. `null`은 "일부러 없앰"이라 저장에서 빼요(없앤 맵의 룬 흔적은 지갑으로). 두 퀘스트를 하나로 합치면 **더 나아간 쪽**을 남겨요(보상을 두 번 받지 않게).
2. **자리**: 서 있던 칸이 막혔거나 맵이 없어졌으면 마지막 쿠션 → 그 맵의 `default` → 시작 맵의 `default`.
3. **룬 흔적**: 벽 속에 묻혔으면 룬을 지갑으로 돌려줘요.
4. **묶음**: 한 칸 상한이 줄었으면 나눠서 빈 가방 칸 → 발밑 바닥으로. 바닥이 맵마다 512개를 넘게 되면 손대지 않아요(손상으로 물어봄).
5. **칸**: 더는 쓸 수 없는 아이템이 든 단축 칸, 요구 지능이 모자란 마술 칸은 비워요(아이템과 배운 마술은 그대로).
6. **퀘스트** (18c): 목표 수나 필요한 개수가 바뀌었으면 개수를 맞추고 "하는 중"인지 "다 이룸"인지 다시 정해요. 보상을 받은 퀘스트는 건드리지 않아요. 목표의 **순서**를 바꾸면 개수가 엉뚱한 목표에 붙으니, 새 목표는 뒤에 더해요.

**표에 없는 모르는 이름은 고치지 않아요.** 전에 정한 대로 손상으로 물어보고, 조용히 버리지 않아요.

이름을 바꿀 때 지킬 것:

- 저장에 들어가는 이름은 아이템 id, 마술 id, 쿠션 id, 퀘스트 id, 맵 파일 위치예요. 이 이름을 바꾸거나 없애면 **같은 변경에서 표에 한 줄** 적어요.
- 늘 **마지막 이름**을 적어요. `a → b`였는데 `b → c`로 또 바꾸면 두 줄 모두 `c`로 고쳐요(이어지는 이름은 거절돼요).
- 쿠션을 **다른 맵으로** 옮길 때는 새 id를 주고 옛 id는 `null`로 적어요(표는 쿠션의 이름만 바꾸고 맵은 안 바꿔요).
- 한 번 없앤 이름을 다른 것에 다시 쓰지 않아요.
- 장비 종류를 바꾸거나 가방 칸 수를 줄이는 것처럼 표로 못 하는 변경은 4절의 버전 변환으로 해요.

## 5. 버전 3 칸

비어 있는 칸(빈 마술 칸, 빈 장비 칸, 빈 가방 칸, 없는 흔적)은 `null`이에요. 빈 글자 `""`는 틀린 값이에요.
id(아이템·마술·쿠션·깃발)는 1~64바이트 글자, 맵은 콘텐츠 폴더 안 위치(`maps/x.json`, `..`·절대 경로 거부)예요.

```json
{
  "schema_version": 3,
  "game_version": "0.1.0",
  "saved_at": 1795400000,
  "play_time_seconds": 1234.5,
  "hero": {
    "name": "바람 고양이",
    "stats": { "vigor": 12, "mind": 10, "endurance": 10, "strength": 11, "intelligence": 20 },
    "runes": 1500,
    "hp": 98,
    "mp": 42.5,
    "position": { "map": "maps/test_meadow.json", "x": 208.0, "y": 408.0 },
    "last_cushion": { "map": "maps/test_meadow.json", "id": "meadow_cushion" },
    "discovered_cushions": ["meadow_cushion"],
    "rune_trace": { "map": "maps/test_meadow.json", "x": 300.0, "y": 410.0, "amount": 250 }
  },
  "spells": {
    "learned": ["star_shard", "moon_blade"],
    "slots": ["star_shard", "moon_blade", null, null],
    "selected": 1
  },
  "inventory": [ { "item": "red_potion", "count": 3 }, null, null ],
  "equipment": { "weapon": "longsword", "head": null, "body": null, "accessory": null },
  "quick_slots": ["red_potion", null, null, null],
  "ground_items": [
    { "map": "maps/test_meadow.json", "items": [ { "item": "slime_gel", "count": 1, "x": 320.0, "y": 400.0 } ] }
  ],
  "quests": [
    { "id": "village_greeting", "state": "reward_claimed", "counts": [] },
    { "id": "meadow_slimes", "state": "active", "counts": [4] }
  ],
  "world_flags": [],
  "clock": { "day": 2, "hour": 18.5 }
}
```

| 칸 | 모양·범위 | 비고 |
|---|---|---|
| `game_version` | 글자 1~32 | 저장한 게임 버전 (읽기만, 판단에 안 씀) |
| `saved_at` | 정수 0~2^53 | 저장한 때 (유닉스 초, UTC). 본/자동 중 새것 고르기 |
| `play_time_seconds` | 0~10^9 | 플레이 시간 |
| `hero.name` | 글자 1~12자(UTF-8, 최대 48바이트) | 주인공 이름 (17a). 제어 문자·방향 바꾸는 글자·폭 없는 글자·앞뒤 공백은 틀린 값 (`is_valid_hero_name`) |
| `hero.stats` | 다섯 칸 모두 1~60 | 레벨·파생값은 저장하지 않고 계산 |
| `hero.runes` | 0~999,999,999 | 룬 지갑 상한 |
| `hero.hp` | 정수 0~100,000 | |
| `hero.mp` | 0~100,000 | 스태미나는 저장하지 않음(불러오면 가득) |
| `hero.position` | 맵 + 픽셀 x,y (0~10^6) | 쓰러진 직후 저장은 "깨어난 뒤" 자리(마지막 쿠션), 아래 6절 |
| `hero.last_cushion` | `null` 또는 맵 + id | 있으면 `discovered_cushions`에도 있어야 함 |
| `hero.discovered_cushions` | id 목록, 최대 512, 겹침 없음 | |
| `hero.rune_trace` | `null` 또는 맵 + x,y + 양(1~999,999,999) | 명세 8.3.1 |
| `spells.learned` | id 목록, 최대 64, 겹침 없음 | 배운 순서 |
| `spells.slots` | 정확히 4칸, id 또는 `null` | 든 마술은 `learned`에 있어야 하고 겹침 없음. 잠긴 칸 여부는 지능으로 계산 |
| `spells.selected` | 0~3 | 고른 칸 |
| `inventory` | 칸 목록 1~256칸, 묶음 또는 `null` | 묶음: `item` + `count` 1~999 |
| `equipment` | 네 칸 `weapon`·`head`·`body`·`accessory`, id 또는 `null` | |
| `quick_slots` | 정확히 4칸, id 또는 `null`, 겹침 없음 | |
| `ground_items` | 맵마다 하나(최대 256, 맵 겹침 없음), 맵마다 묶음 최대 512 | 튀어 오름·알림 같은 연출 상태는 저장하지 않음 |
| `quests` | 최대 256, id 겹침 없음. `state`: `active`·`completed`·`reward_claimed`, `counts`: 0~999 목록(최대 16) | 받은 적 있는 퀘스트만 (18c). `counts`는 목표 순서대로, 보상을 받았으면 빈 목록 |
| `world_flags` | id 목록, 최대 4096, 겹침 없음 | 19b부터 씀: 쓰러뜨린 보스 `boss:<맵 id>/<보스 엔티티 id>` (예: `boss:cave/cave_queen`). 게임(`game::WorldFlags`)은 1~64바이트가 아닌 깃발이나 4096개를 넘는 깃발은 세우지 않아요(못 읽는 저장이 생기지 않게). 모르는 깃발은 해가 없어서 콘텐츠 검사는 하지 않아요. 칸은 버전 1부터 있었으므로 스키마 버전은 그대로 3 |
| `clock` | `day` 0~10^6, `hour` 0 이상 24 미만 | 게임 시계 |

모르는 칸이 더 있어도 무시해요(앞으로 더할 칸을 옛 게임이 읽어도 깨지지 않게).

## 6. 언제 무엇을 쓰나 (명세 12.3, 16b·16c)

불러오면 저장된 맵의 저장된 발 위치에 서서(앉지 않음) 시작하고, HP·MP는 저장값, 스태미나는 가득, 시계와 플레이 시간은 이어져요.

| 때 | 파일 | 위치·상태 |
|---|---|---|
| 쿠션에서 쉬기 (16b ✅) | 본 | 쿠션 자리, 회복된 상태 (같은 맵을 새로 읽은 뒤). 실패하면 쉬기는 그대로, "저장하지 못했다" 배너 |
| 쿠션 메뉴 "저장" (16c ✅) | 본 | 쿠션 자리. 메뉴는 열린 채 |
| 쓰러진 직후 (16c ✅) | 본 + 자동 | 룬을 잃은 **그 박자**에 **깨어난 뒤 상태**: 마지막 쿠션 자리(없으면 맵 기본 자리), HP·MP 가득, 룬은 잃은 뒤, 새 흔적 (2026-11-24 개발자와 정함). 부활 맵 파일만 읽어 자리를 구함(`wake_place`). 부활할 때는 다시 저장하지 않음 |
| 지역 전환 (16c ✅) | 자동 | 출구로 들어온 새 지역 입구, 들고 온 HP·MP. 부활 자리는 마지막 쿠션 그대로 |
| 룬 흔적 되찾기 | 저장 안 함 | 명세 12.3 |

저장이 성공하면 화면 오른쪽 위에 저장 아이콘(금빛 잎)이 잠깐 떠요. 어느 저장이든 실패하면 "저장하지 못했다" 배너가 뜨고 게임은 그대로 계속해요(이유는 로그). 쿠션 밖에서는 직접 저장할 수 없어요(일시정지 메뉴에는 안내만). `saved_at`은 초 단위라, 같은 초에 본과 자동을 쓰면 불러올 때 본을 써요.

## 7. 설정 파일 `settings.json` (명세 13.3, 17b)

게임 저장과 따로, 슬롯과 상관없이 하나예요. 위치는 `%APPDATA%\ProjectWIND\settings.json`(`SDL_GetPrefPath`), 시험 실행은 `--settings-dir 폴더`로 바꿔요(파일 이름은 코드가 정함). 사용자 폴더를 모르면 기본값으로 켜지고 저장하지 않아요(로그 경고).

- 쓰기: 설정 화면에서 **적용**할 때만, 저장 파일과 같은 안전한 쓰기(`.tmp`에 쓰고 바꿔 넣기, `save::write_file_atomically`). 실패해도 적용은 그대로이고 이유는 로그.
- 읽기: 64 KB를 넘거나, JSON이 아니거나, 최상위 `settings_version`이 정수 1이 아니면 **전부 기본값**(`Unreadable`). 파일이 없으면 기본값(`Missing`).
- 한 칸이 틀리면(종류·범위) **그 칸만 기본값**으로 두고 나머지는 읽어요(`Repaired`, 칸마다 로그 한 줄). 없는 칸·없는 묶음도 기본값.
- `keys`는 예외: 동작 하나라도 틀리면(모르는 키 이름, 바꿀 수 없는 키, 4개 이상, 같은 키 두 번) **키 설정 전체**를 기본으로 돌려요. 키끼리 엮여 있어서 반만 고치면 겹칠 수 있기 때문이에요. 파일에 없는 동작은 기본 키를 채우고, 그 기본 키가 이미 쓰였으면 역시 전체를 기본으로.
- 버전 변환은 아직 없어요(버전 1뿐). 버전이 바뀌면 저장 파일처럼 단계 함수와 테스트를 둬요.

```json
{
  "settings_version": 1,
  "display": { "window_mode": "windowed", "window_scale": 2, "vsync": true, "frame_limit": 0 },
  "accessibility": { "shake": 100, "flash": 100 },
  "audio": { "master": 100, "music": 80, "effects": 80 },
  "keys": { "move_up": ["up", "w", null], "attack": ["j", "z", null], "...": [] }
}
```

| 칸 | 값 | 기본 |
|---|---|---|
| `display.window_mode` | `"windowed"` 또는 `"fullscreen"`(테두리 없는 바탕화면 크기) | `"windowed"` |
| `display.window_scale` | 정수 1~12 (창 = 640×360 × 배율, 화면보다 크면 맞는 가장 큰 배율) | 2 |
| `display.vsync` | true/false | true |
| `display.frame_limit` | 30, 60, 120, 144, 0(제한 없음) 중 하나 | 0 |
| `accessibility.shake`, `flash` | 정수 0~100 (%) | 100 |
| `audio.master`, `music`, `effects` | 정수 0~100 (%), 17c부터 들림 | 100, 80, 80 |
| `keys.<동작>` | 키 이름 3칸 배열, 빈 칸은 `null` | 기본 키표 |

동작 id: `move_up move_down move_left move_right run dodge attack cast next_spell interact menu bag quick_1 quick_2 quick_3 quick_4`. 키 이름은 `--press`와 같은 이름표(`a`~`z`, `0`~`9`, `up` `down` `left` `right` `space` `tab` `shift` `ctrl` `alt`, `engine/input/key_names`). Esc·Enter·Backspace·F3~F7·F12는 바꿀 수 없는 키라 파일에 있으면 틀린 값이에요.

실행 옵션 `--width`/`--height`(창 크기)와 `--shake`/`--flash`는 **이번 실행에만** 이기고 파일을 바꾸지 않아요. 설정 화면에서 적용하면 그때부터는 고른 설정이 이겨요(2026-12-07 개발자와 정함).
