// 이 파일은 무엇을 하나요?
// 몬스터 설명 파일을 한 칸씩 확인하며 읽는 곳이에요. (11a)
// 19b: 공격 칸은 글자(파일 위치) 또는 묶음 { path, min_range, max_range, enraged_only }이고,
//      성남 단계(enrage)와 보스(boss) 칸이 생겼어요.

#include "wind/content/monster_loader.hpp"

#include "wind/content/attack_loader.hpp"
#include "wind/content/body_readers.hpp"
#include "wind/content/combat_readers.hpp"
#include "wind/content/content_path.hpp"
#include "wind/content/drop_table_reader.hpp"
#include "wind/content/json_file.hpp"
#include "wind/content/json_reader.hpp"
#include "wind/content/sound_id.hpp"

#include <optional>
#include <string>
#include <vector>
#include <utility>

namespace wind::content {
namespace {

constexpr std::size_t kMaxIdLength = 64;    // id 글자 수 상한 (바이트)
constexpr std::size_t kMaxNameLength = 64;  // 이름 상한 (바이트, 한글 한 글자 = 3바이트)
constexpr std::int64_t kMaxHp = 99999;      // HP 상한 (피해 상한과 같아요)
constexpr double kMaxPower = 9999.0;        // 공격력·방어력 상한
constexpr double kMinSpeed = 1.0;           // 빠르기 최소 (0이면 영원히 못 움직여요, 픽셀/초)
constexpr double kMaxSpeed = 400.0;         // 빠르기 최대 (구르기 속도쯤)
constexpr double kMaxRange = 2000.0;        // 감지·공격·추적 거리 최대 (픽셀)
constexpr double kMaxWanderRadius = 512.0;  // 배회 반지름 최대 (픽셀)
constexpr double kMaxPause = 30.0;          // 배회 쉬는 시간 최대 (초)
constexpr double kMinBody = 1.0;            // 발 상자 최소 (픽셀)
constexpr double kMaxBody = 64.0;           // 발 상자 최대 (두 칸)
constexpr double kMaxNotice = 2.0;          // 알아채기 멈춤 최대 (초)
constexpr std::size_t kMaxAttacks = 6;      // 공격 목록 최대 (명세 14.4)
constexpr double kMaxStagger = 2.0;         // 맞았을 때 움찔 최대 (초)
constexpr std::int64_t kMaxRuneReward = 9999999;  // 한 마리가 주는 룬 상한 (보스도 넉넉히)
constexpr double kMinEnrageHp = 0.01;       // 성나는 HP 비율 최소 (0이면 영영 안 성나요)
constexpr double kMaxEnrageHp = 0.99;       // 최대 (1이면 처음부터 성나 있어요)
constexpr double kMaxSpeedScale = 3.0;      // 성났을 때 빨라지는 배수 최대

// 공격 목록 한 줄을 읽은 결과: 공격 파일 위치와 쓰는 거리
struct AttackEntry {
    std::optional<std::string> path;  // 콘텐츠 폴더 안 위치 (틀리면 없음)
    combat::AttackChoice choice;      // 쓰는 거리 (글자 줄이면 기본값)
    bool ok = true;                   // 묶음 칸이 모두 맞았나
};

// 공격 목록 한 줄: "attacks/x.json" 또는 { "path": ..., "min_range": 0, "max_range": 60, "enraged_only": true } (19b)
AttackEntry read_attack_entry(JsonReader& reader, const nlohmann::json& item, const std::string& field) {
    AttackEntry entry;
    if (item.is_string()) {  // 글자 줄: 파일 위치만 (기본 거리)
        entry.path = normalize_content_path(item.get<std::string>());
        return entry;
    }
    if (!item.is_object()) return entry;  // 글자도 묶음도 아니면 위치 없음 (아래에서 공책에 적어요)
    JsonReader inner(item, reader.file(), field, reader.errors());
    entry.path = inner.content_path("path");  // 틀리면 공책에 적혀요
    if (inner.has("min_range")) {
        const auto min = inner.number("min_range", 0.0, kMaxRange);
        entry.ok = entry.ok && min.has_value();
        if (min) entry.choice.min_range = static_cast<float>(*min);
    }
    if (inner.has("max_range")) {
        const auto max = inner.number("max_range", 1.0, kMaxRange);
        entry.ok = entry.ok && max.has_value();
        if (max) entry.choice.max_range = static_cast<float>(*max);
    }
    if (inner.has("enraged_only")) {
        const auto only = inner.boolean("enraged_only");
        entry.ok = entry.ok && only.has_value();
        if (only) entry.choice.enraged_only = *only;
    }
    if (!entry.path) entry.ok = false;
    return entry;
}

// "wander": { "radius": 40, "speed": 18, "pause": [1.0, 2.5] }
std::optional<combat::WanderData> read_wander(JsonReader& parent) {
    const auto* object = parent.object("wander");
    if (object == nullptr) return std::nullopt;
    JsonReader reader(*object, parent.file(), parent.field_path("wander"), parent.errors());
    const auto radius = reader.number("radius", 0.0, kMaxWanderRadius);  // 0이면 제자리에서만 쉬어요
    const auto speed = reader.number("speed", kMinSpeed, kMaxSpeed);     // 배회 걸음
    const auto pause = read_number_pair(reader, "pause", 0.0, kMaxPause);  // [최소, 최대] 쉬는 시간
    if (!radius || !speed || !pause) return std::nullopt;
    if ((*pause)[0] > (*pause)[1]) {  // 최소가 최대보다 크면 틀린 것
        reader.error(reader.field_path("pause"), "expected [min, max] with min <= max");
        return std::nullopt;
    }
    return combat::WanderData{static_cast<float>(*radius), static_cast<float>(*speed),
                              static_cast<float>((*pause)[0]), static_cast<float>((*pause)[1])};
}

// 읽은 공격 목록: 공격들과 쓰는 거리 (같은 순서)
struct AttackList {
    std::vector<combat::AttackData> attacks;
    std::vector<combat::AttackChoice> choices;
};

// "attacks": ["attacks/slime_hop.json", { "path": ... }] — 공격 파일들을 읽어요 (11b, 19b).
// 실패한 파일의 오류도 공책에 옮겨 적어요.
AttackList read_attacks(JsonReader& reader, const AttackSource& load_attack) {
    AttackList result;
    auto& attacks = result.attacks;
    const auto* list = reader.array("attacks", kMaxAttacks);  // 없거나 너무 많으면 공책에 적혀요
    if (list == nullptr) return result;
    if (list->empty()) {                                       // 공격이 하나도 없으면 덤빌 수 없어요
        reader.error("attacks", "needs at least one attack");
        return result;
    }
    for (std::size_t i = 0; i < list->size(); ++i) {
        const auto field = reader.index_path("attacks", i);
        const auto entry = read_attack_entry(reader, (*list)[i], field);
        if (!entry.ok || !entry.path) {                        // 위치가 틀리거나 묶음 칸이 틀리면
            if (!entry.path) reader.error(field, "expected a path inside the content folder");
            continue;
        }
        const auto& path = entry.path;
        auto loaded = load_attack(*path);                      // 공격 파일 읽기
        if (!loaded.ok()) {
            reader.error(field, "attack file failed to load: " + *path);
            for (auto& e : loaded.errors) {                    // 그 파일의 오류도 옮겨 적기
                reader.errors().add(std::move(e.file), std::move(e.field), std::move(e.message));
            }
            continue;
        }
        attacks.push_back(std::move(*loaded.value));
        result.choices.push_back(entry.choice);
    }
    return result;
}

// "enrage": { "below_hp": 0.5, "speed_scale": 1.35 } — 성남 단계 (선택, 19b). 없으면 nullopt, 틀리면 공책에 적혀요
std::optional<combat::EnrageData> read_enrage(JsonReader& parent, bool& ok) {
    ok = true;
    if (!parent.has("enrage")) return std::nullopt;  // 없으면 성나지 않는 몬스터
    const auto* object = parent.object("enrage");
    if (object == nullptr) {  // 칸이 있는데 묶음이 아니면 틀린 것 (공책에 적혀요)
        ok = false;
        return std::nullopt;
    }
    JsonReader reader(*object, parent.file(), parent.field_path("enrage"), parent.errors());
    const auto below = reader.number("below_hp", kMinEnrageHp, kMaxEnrageHp);
    const auto scale = reader.number("speed_scale", 1.0, kMaxSpeedScale);
    ok = below.has_value() && scale.has_value();
    if (!ok) return std::nullopt;
    return combat::EnrageData{static_cast<float>(*below), static_cast<float>(*scale)};
}

// 보스 별칭(등장 자막의 작은 글씨)의 최대 길이 (바이트, 한글 21자쯤)
constexpr std::size_t kMaxEpithetBytes = 64;

// 없어도 되는 소리 id 칸 (19c): 칸이 있는데 틀리면 ok를 끄고(공책에는 이미 적혀요), 맞으면 넣어요
void read_boss_sound(JsonReader& reader, std::string_view key, std::string& out, bool& ok) {
    if (!reader.has(key)) return;
    const auto id = read_optional_sound_id(reader, key);
    if (id) out = *id;
    else ok = false;
}

// "boss": { "teaches_spell": "comet_beam", "music": "boss", "epithet": "…", "roar_sfx": "boss_roar" }
// 보스 (선택, 19b). 칸은 모두 선택이에요. 음악·별칭·포효는 19c 등장 장면과 싸움 음악
std::optional<combat::BossData> read_boss(JsonReader& parent, bool& ok) {
    ok = true;
    if (!parent.has("boss")) return std::nullopt;  // 없으면 보스가 아니에요
    const auto* object = parent.object("boss");
    if (object == nullptr) {  // 묶음이 아니면 틀린 것 (공책에 적혀요)
        ok = false;
        return std::nullopt;
    }
    JsonReader reader(*object, parent.file(), parent.field_path("boss"), parent.errors());
    combat::BossData boss;
    ok = true;
    if (reader.has("teaches_spell")) {
        const auto spell = reader.string("teaches_spell", kMaxIdLength);
        ok = spell.has_value() && !spell->empty();
        if (!ok && spell) reader.error(reader.field_path("teaches_spell"), "must not be empty");
        if (spell) boss.teaches_spell = *spell;
    }
    read_boss_sound(reader, "music", boss.music, ok);        // 싸움 음악 (19c)
    read_boss_sound(reader, "roar_sfx", boss.roar_sfx, ok);  // 포효 소리 (19c)
    if (reader.has("epithet")) {                             // 등장 자막 별칭 (19c)
        const auto epithet = reader.string("epithet", kMaxEpithetBytes);
        if (epithet && epithet->empty()) reader.error(reader.field_path("epithet"), "must not be empty");
        if (!epithet || epithet->empty()) ok = false;
        else boss.epithet = *epithet;
    }
    if (!ok) return std::nullopt;
    return boss;
}

// 공격 거리 검사 (19b): 최대 거리는 attack_range 이하, 최소 < 최대, 성남 공격은 enrage가 있어야 하고,
// 언제나 쓸 수 있는(성남 아님) 가까운 공격(최소 0)이 하나는 있어야 해요. 아니면 바짝 붙은 주인공에게 아무것도 못 해요.
void check_attack_choices(const combat::MonsterData& data, JsonReader& reader) {
    bool close_attack = false;  // 최소 0이고 언제나 쓸 수 있는 공격이 있나
    for (std::size_t i = 0; i < data.attack_choices.size(); ++i) {
        const auto& choice = data.attack_choices[i];
        const auto field = reader.index_path("attacks", i);
        const float max = choice.max_range > 0.0f ? choice.max_range : data.attack_range;
        if (max > data.attack_range) reader.error(field, "max_range must not be larger than attack_range");
        if (choice.min_range >= max) reader.error(field, "min_range must be smaller than max_range");
        if (choice.enraged_only && !data.enrage) reader.error(field, "enraged_only needs an enrage block");
        if (choice.min_range <= 0.0f && !choice.enraged_only) close_attack = true;
    }
    if (!close_attack) reader.error("attacks", "needs one attack with min_range 0 that is not enraged_only");
}

// 거리 순서 검사: 공격 거리 <= 감지 거리 <= 추적 한계 거리, 배회 반지름 + 감지 거리 <= 추적 한계 거리.
// 순서가 틀리면 "알아채기 전에 공격"이나 "알아채자마자 포기" 같은 이상한 행동이 나와요.
// (배회 끝에서 감지 거리 끝의 주인공을 알아채도, 그 주인공은 아직 추적 한계 안에 있어야 해요)
void check_ranges(const combat::MonsterData& data, JsonReader& reader) {
    if (data.attack_range > data.detect_range) {
        reader.error("attack_range", "must not be larger than detect_range");
    }
    if (data.detect_range > data.leash_range) {
        reader.error("detect_range", "must not be larger than leash_range");
    }
    if (data.wander.radius + data.detect_range > data.leash_range) {
        reader.error("wander.radius", "wander.radius + detect_range must not be larger than leash_range");
    }
    // 물러나는 거리는 공격 거리보다 짧아야 해요. 아니면 늘 물러나기만 하고 공격하지 못해요 (13c)
    if (data.keep_away > 0.0f && data.keep_away >= data.attack_range) {
        reader.error("keep_away", "must be smaller than attack_range");
    }
}

}  // namespace

LoadResult<combat::MonsterData> parse_monster(const nlohmann::json& document, const std::string& file,
                                              const AttackSource& load_attack) {
    ErrorList errors;                               // 틀린 곳 공책
    JsonReader reader(document, file, "", errors);  // 맨 바깥 { } 읽기 도우미
    if (!reader.valid() || !reader.schema_version(kMonsterSchemaVersion)) {
        if (errors.empty()) errors.add(file, "", "expected a JSON object");
        return {std::nullopt, errors.take()};
    }
    auto id = reader.string("id", kMaxIdLength);                              // 이름표
    auto name = reader.string("name", kMaxNameLength);                        // 보여 줄 이름
    const auto max_hp = reader.integer("max_hp", 1, kMaxHp);                  // 가득 찬 HP
    const auto attack = reader.number("attack_power", 0.0, kMaxPower);        // 공격력
    const auto defense = reader.number("defense", 0.0, kMaxPower);            // 방어력
    const auto runes = reader.integer("rune_reward", 0, kMaxRuneReward);      // 주는 룬 (13a)
    const auto move_speed = reader.number("move_speed", kMinSpeed, kMaxSpeed);  // 쫓는 빠르기
    const auto detect = reader.number("detect_range", 1.0, kMaxRange);        // 알아채는 거리
    const auto attack_range = reader.number("attack_range", 1.0, kMaxRange);  // 공격 예고 거리
    const auto leash = reader.number("leash_range", 1.0, kMaxRange);          // 추적 한계 거리
    const auto notice = reader.number("notice_seconds", 0.0, kMaxNotice);     // 알아채기 멈춤
    const auto wander = read_wander(reader);                                  // 배회
    const auto body = read_number_pair(reader, "body", kMinBody, kMaxBody);   // 발 상자 [가로, 세로]
    const auto hurtbox = read_hurtbox(reader);                                // 맞는 상자
    auto sprite = read_sprite_strip(reader);                                  // 그림 띠
    auto attack_list = read_attacks(reader, load_attack);                     // 공격 목록 (11b, 19b)
    auto& attacks = attack_list.attacks;
    const auto stagger = reader.number("stagger_seconds", 0.0, kMaxStagger);  // 맞으면 움찔 (11d)
    std::optional<std::string> death_fx;                                      // 사라질 때 효과 (선택, 11d)
    if (reader.has("death_fx")) death_fx = reader.content_path("death_fx");    // 틀리면 공책에 적혀 거절돼요
    auto drops = read_drop_table(reader);                                     // 드롭 표 (선택, 14b)
    bool enrage_ok = true;
    bool boss_ok = true;
    auto enrage = read_enrage(reader, enrage_ok);                             // 성남 단계 (선택, 19b)
    auto boss = read_boss(reader, boss_ok);                                   // 보스 (선택, 19b)
    if (!enrage_ok || !boss_ok) {
        if (errors.empty()) errors.add(file, "", "enrage or boss block is invalid");
        return {std::nullopt, errors.take()};
    }
    if (!id || !name || !max_hp || !attack || !defense || !runes || !move_speed || !detect || !attack_range ||
        !leash || !notice || !wander || !body || !hurtbox || !sprite || attacks.empty() || !stagger || !drops) {
        if (errors.empty()) errors.add(file, "", "monster is incomplete");
        return {std::nullopt, errors.take()};
    }
    combat::MonsterData data;  // 칸마다 통과! 값을 담고 서로의 관계를 확인해요
    data.id = std::move(*id);
    data.name = std::move(*name);
    data.max_hp = static_cast<int>(*max_hp);
    data.attack_power = static_cast<float>(*attack);
    data.defense = static_cast<float>(*defense);
    data.rune_reward = static_cast<int>(*runes);
    data.move_speed = static_cast<float>(*move_speed);
    data.detect_range = static_cast<float>(*detect);
    data.attack_range = static_cast<float>(*attack_range);
    data.leash_range = static_cast<float>(*leash);
    data.notice_seconds = static_cast<float>(*notice);
    data.wander = *wander;
    data.body_width = static_cast<float>((*body)[0]);
    data.body_height = static_cast<float>((*body)[1]);
    data.hurtbox = *hurtbox;
    data.sprite = std::move(*sprite);
    data.attacks = std::move(attacks);
    data.attack_choices = std::move(attack_list.choices);
    data.enrage = enrage;
    data.boss = std::move(boss);
    data.stagger_seconds = static_cast<float>(*stagger);
    data.death_fx = std::move(death_fx);
    data.drops = std::move(*drops);
    if (reader.has("keep_away")) {  // 물러나는 거리 (선택, 13c). 틀리면 공책에 적혀서 아래에서 거절돼요
        if (const auto keep = reader.number("keep_away", 0.0, kMaxRange)) data.keep_away = static_cast<float>(*keep);
    }
    check_ranges(data, reader);          // 거리 순서
    check_attack_choices(data, reader);  // 공격마다 쓰는 거리 (19b)
    if (!errors.empty()) {
        return {std::nullopt, errors.take()};
    }
    return {std::move(data), {}};
}

LoadResult<combat::MonsterData> load_monster_file(const std::filesystem::path& content_root,
                                                  std::string_view path) {
    ErrorList errors;
    const std::string name(path);
    const auto file = resolve_content_path(content_root, path);  // 콘텐츠 폴더 안인지 문지기 검사
    if (!file) {
        errors.add(name, "", "path must stay inside the content folder");
        return {std::nullopt, errors.take()};
    }
    const auto document = read_json_file(*file, name, errors);  // 파일 읽어서 JSON으로
    if (!document) return {std::nullopt, errors.take()};
    // 공격 파일도 같은 콘텐츠 폴더에서 읽어요
    return parse_monster(*document, name, [&content_root](std::string_view attack_path) {
        return load_attack_file(content_root, attack_path);
    });
}

}  // namespace wind::content
