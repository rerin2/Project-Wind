// 이 파일은 무엇을 하나요?
// 몬스터 설명 파일 읽기를 숙제 검사(테스트)해요. (11a)
// - 저장소의 진짜 슬라임 파일이 검사를 통과하나
// - 범위 밖 숫자, 폴더 밖 그림, 거리 순서가 틀린 파일, 쉬는 시간 [최소, 최대]가 뒤집힌 파일은 거절하나
// - 공격 목록(11b): 비었거나, 못 읽는 공격 파일이 있으면 거절하나
// - 19b: 공격 칸 묶음(쓰는 거리·성남 전용), 성남 단계, 보스 칸, 수정 여왕 파일
#include "wind/content/monster_loader.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <string_view>

namespace {

using nlohmann::json;

// 통과하는 몬스터 설명 (테스트마다 한 칸씩 망가뜨려요)
json make_monster() {
    return json{{"schema_version", 1},
                {"id", "slime"},
                {"name", "슬라임"},
                {"max_hp", 30},
                {"attack_power", 4},
                {"defense", 0},
                {"rune_reward", 12},
                {"move_speed", 40},
                {"detect_range", 120},
                {"attack_range", 28},
                {"leash_range", 260},
                {"notice_seconds", 0.4},
                {"wander", {{"radius", 40}, {"speed", 18}, {"pause", {1.0, 2.5}}}},
                {"body", {12, 6}},
                {"hurtbox", {{"offset", {-9, -13}}, {"size", {18, 13}}}},
                {"sprite", {{"image", "monsters/s.bmp"}, {"frame", {24, 24}}, {"origin", {12, 21}}}},
                {"attacks", {"attacks/hop.json"}},
                {"stagger_seconds", 0.25}};
}

// 오류 목록에 이 칸 주소의 오류가 있나요?
bool has_error_at(const std::vector<wind::content::ContentError>& errors, std::string_view field) {
    return std::ranges::any_of(errors, [field](const auto& e) { return e.field == field; });
}

// 가짜 공격 파일 읽기: "attacks/hop.json"만 있고, 다른 위치는 "파일 없음"이에요.
wind::content::LoadResult<wind::combat::AttackData> fake_attack(std::string_view path) {
    if (path != "attacks/hop.json") {
        wind::content::ErrorList errors;
        errors.add(std::string(path), "", "file not found");
        return {std::nullopt, errors.take()};
    }
    wind::combat::AttackData attack;
    attack.id = "hop";
    attack.active = 0.25f;
    attack.lunge = 40.0f;
    return {attack, {}};
}

// 가짜 공격 읽기로 몬스터 설명을 검사해요
wind::content::LoadResult<wind::combat::MonsterData> parse(const json& doc) {
    return wind::content::parse_monster(doc, "m.json", fake_attack);
}

TEST(MonsterLoader, ParsesMonster) {
    const auto result = parse(make_monster());
    ASSERT_TRUE(result.ok()) << wind::content::to_string(result.errors.front());
    EXPECT_FLOAT_EQ(result.value->notice_seconds, 0.4f);
    ASSERT_EQ(result.value->attacks.size(), 1u);         // 공격 목록 (11b)
    EXPECT_FLOAT_EQ(result.value->attacks[0].lunge, 40.0f);
    EXPECT_EQ(result.value->max_hp, 30);
    EXPECT_FLOAT_EQ(result.value->detect_range, 120.0f);
    EXPECT_FLOAT_EQ(result.value->wander.pause_max, 2.5f);
    EXPECT_FLOAT_EQ(result.value->body_width, 12.0f);
    EXPECT_FLOAT_EQ(result.value->hurtbox.h, 13.0f);
    EXPECT_EQ(result.value->sprite.origin_y, 21);
}

TEST(MonsterLoader, RejectsBadValues) {
    auto doc = make_monster();
    doc["max_hp"] = 0;                        // HP는 1 이상
    doc["move_speed"] = 0;                    // 0이면 못 움직여요
    doc["defense"] = -1;                      // 방어력은 0 이상
    doc["body"] = {0, 6};                     // 발 상자 크기 0
    doc["sprite"]["image"] = "../evil.bmp";   // 콘텐츠 폴더 밖
    doc["wander"]["speed"] = 1000;            // 너무 빨라요
    const auto result = parse(doc);
    EXPECT_FALSE(result.ok());
    EXPECT_TRUE(has_error_at(result.errors, "max_hp"));
    EXPECT_TRUE(has_error_at(result.errors, "move_speed"));
    EXPECT_TRUE(has_error_at(result.errors, "defense"));
    EXPECT_TRUE(has_error_at(result.errors, "body"));
    EXPECT_TRUE(has_error_at(result.errors, "sprite.image"));
    EXPECT_TRUE(has_error_at(result.errors, "wander.speed"));
}

TEST(MonsterLoader, RejectsRangesOutOfOrder) {
    auto doc = make_monster();
    doc["attack_range"] = 150;  // 감지(120)보다 멀리서 공격하면 알아채기 전에 덤벼요
    doc["detect_range"] = 300;  // 추적 한계(260)보다 멀리서 알아채면 알아채자마자 포기해요
    const auto result = parse(doc);
    EXPECT_FALSE(result.ok());
    EXPECT_TRUE(has_error_at(result.errors, "detect_range"));

    auto attack_doc = make_monster();
    attack_doc["attack_range"] = 150;  // 감지 120보다 커요
    const auto attack_result = parse(attack_doc);
    EXPECT_FALSE(attack_result.ok());
    EXPECT_TRUE(has_error_at(attack_result.errors, "attack_range"));

    auto wander_doc = make_monster();
    wander_doc["wander"]["radius"] = 150;  // 150 + 감지 120 = 270 > 추적 한계 260: 알아채자마자 포기할 수 있어요
    const auto wander_result = parse(wander_doc);
    EXPECT_FALSE(wander_result.ok());
    EXPECT_TRUE(has_error_at(wander_result.errors, "wander.radius"));
}

TEST(MonsterLoader, RejectsBadAttackList) {
    auto empty = make_monster();
    empty["attacks"] = json::array();  // 공격이 하나도 없으면 덤빌 수 없어요
    const auto empty_result = parse(empty);
    EXPECT_FALSE(empty_result.ok());
    EXPECT_TRUE(has_error_at(empty_result.errors, "attacks"));

    auto missing = make_monster();
    missing["attacks"] = {"attacks/hop.json", "attacks/nope.json"};  // 두 번째 파일이 없어요
    const auto missing_result = parse(missing);
    EXPECT_FALSE(missing_result.ok());
    EXPECT_TRUE(has_error_at(missing_result.errors, "attacks[1]"));

    auto escape = make_monster();
    escape["attacks"] = {"../evil.json"};  // 콘텐츠 폴더 밖
    EXPECT_FALSE(parse(escape).ok());
}

// 11d: 움찔 시간은 0~2초, 사라질 때 효과(death_fx)는 없어도 되고 있으면 콘텐츠 폴더 안이어야 해요
TEST(MonsterLoader, ReadsStaggerAndOptionalDeathFx) {
    const auto plain = parse(make_monster());
    ASSERT_TRUE(plain.ok());
    EXPECT_FLOAT_EQ(plain.value->stagger_seconds, 0.25f);
    EXPECT_FALSE(plain.value->death_fx.has_value());  // 없으면 효과 없이 사라져요

    auto with_fx = make_monster();
    with_fx["death_fx"] = "fx\\slime_burst.json";
    const auto fx = parse(with_fx);
    ASSERT_TRUE(fx.ok());
    EXPECT_EQ(*fx.value->death_fx, "fx/slime_burst.json");  // "\"는 "/"로 정리돼요

    auto bad = make_monster();
    bad["death_fx"] = "../evil.json";  // 콘텐츠 폴더 밖
    bad["stagger_seconds"] = 5;        // 너무 길어요
    const auto result = parse(bad);
    EXPECT_FALSE(result.ok());
    EXPECT_TRUE(has_error_at(result.errors, "death_fx"));
    EXPECT_TRUE(has_error_at(result.errors, "stagger_seconds"));
}

TEST(MonsterLoader, RejectsReversedPause) {
    auto doc = make_monster();
    doc["wander"]["pause"] = {3.0, 1.0};  // 최소가 최대보다 커요
    const auto result = parse(doc);
    EXPECT_FALSE(result.ok());
    EXPECT_TRUE(has_error_at(result.errors, "wander.pause"));
}

TEST(MonsterLoader, RejectsMissingFieldsAndWrongVersion) {
    auto doc = make_monster();
    doc.erase("leash_range");  // 꼭 있어야 하는 칸
    EXPECT_FALSE(parse(doc).ok());

    auto old = make_monster();
    old["schema_version"] = 2;  // 모르는 양식 버전
    EXPECT_FALSE(parse(old).ok());

    EXPECT_FALSE(parse(json::array()).ok());  // { } 묶음이 아님
}

TEST(MonsterLoader, PathOutsideContentIsRejected) {
    const auto result = wind::content::load_monster_file(WIND_TEST_CONTENT_DIR, "../secret.json");
    EXPECT_FALSE(result.ok());
}

TEST(MonsterLoader, ShippedSlimeIsValid) {
    const auto result = wind::content::load_monster_file(WIND_TEST_CONTENT_DIR, "monsters/slime_green.json");
    ASSERT_TRUE(result.ok()) << wind::content::to_string(result.errors.front());
    EXPECT_EQ(result.value->id, "slime_green");
    ASSERT_EQ(result.value->attacks.size(), 1u);  // 진짜 공격 파일(slime_hop)도 함께 읽어요
    EXPECT_EQ(result.value->attacks[0].id, "slime_hop");
}

}  // namespace

// 13c: 저장소의 새 몬스터 세 종류가 열리고, keep_away는 공격 거리보다 짧아야 해요
TEST(MonsterLoader, RepositoryMonstersLoad) {
    for (const char* path : {"monsters/slime_green.json", "monsters/bat.json", "monsters/mushroom.json",
                             "monsters/frog.json", "monsters/crystal_beetle.json", "monsters/crystal_queen.json"}) {
        const auto result = wind::content::load_monster_file(WIND_TEST_CONTENT_DIR, path);
        ASSERT_TRUE(result.ok()) << path << ": " << wind::content::to_string(result.errors.front());
    }
    const auto frog = wind::content::load_monster_file(WIND_TEST_CONTENT_DIR, "monsters/frog.json");
    EXPECT_FLOAT_EQ(frog.value->keep_away, 70.0f);
    EXPECT_TRUE(frog.value->attacks.front().projectile.has_value());  // 침
}

// 19a 수정 갑옷벌레: 단단하고(방어 6) 멀리서 길게 돌진해요. 돌진(lunge)이 공격 거리보다 길어서
// 예고를 본 뒤 옆으로 비키거나 구르지 않으면 닿아요. 침이 아니라 몸으로 부딪혀요.
TEST(MonsterLoader, CrystalBeetleChargesFromFarAndIsArmored) {
    const auto beetle = wind::content::load_monster_file(WIND_TEST_CONTENT_DIR, "monsters/crystal_beetle.json");
    ASSERT_TRUE(beetle.ok()) << wind::content::to_string(beetle.errors.front());
    const auto& data = *beetle.value;
    EXPECT_GT(data.defense, 0.0f);
    const auto& charge = data.attacks.front();
    EXPECT_FALSE(charge.projectile.has_value());
    EXPECT_GE(charge.lunge, data.attack_range);  // 공격 거리 끝에서 시작해도 주인공 자리까지 닿아요
}

TEST(MonsterLoader, KeepAwayMustBeShorterThanAttackRange) {
    auto doc = make_monster();
    doc["keep_away"] = 28;  // 공격 거리 28과 같으면 늘 물러나기만 해요
    EXPECT_TRUE(has_error_at(parse(doc).errors, "keep_away"));
    doc["keep_away"] = 10;
    EXPECT_TRUE(parse(doc).ok());
}

// ---- 드롭 표 (14b) ----

namespace {

TEST(MonsterLoader, DropsAreOptional) {
    const auto result = parse(make_monster());
    ASSERT_TRUE(result.ok());
    EXPECT_TRUE(result.value->drops.empty());  // 칸이 없으면 아무것도 안 떨어뜨려요
}

TEST(MonsterLoader, ReadsDropTable) {
    auto doc = make_monster();
    doc["drops"] = json::array({json{{"item", "jelly"}, {"chance", 0.5}, {"count", {1, 3}}},
                                json{{"item", "potion"}, {"chance", 1}, {"count", 2}},
                                json{{"item", "gem"}, {"chance", 0.05}}});
    const auto result = parse(doc);
    ASSERT_TRUE(result.ok()) << wind::content::to_string(result.errors.front());
    const auto& drops = result.value->drops;
    ASSERT_EQ(drops.size(), 3u);
    EXPECT_EQ(drops[0].item_id, "jelly");
    EXPECT_FLOAT_EQ(drops[0].chance, 0.5f);
    EXPECT_EQ(drops[0].min_count, 1);
    EXPECT_EQ(drops[0].max_count, 3);
    EXPECT_EQ(drops[1].min_count, 2);  // 숫자 하나면 최소 = 최대
    EXPECT_EQ(drops[1].max_count, 2);
    EXPECT_EQ(drops[2].min_count, 1);  // count가 없으면 1개
    EXPECT_EQ(drops[2].max_count, 1);
}

TEST(MonsterLoader, RejectsBadDropLines) {
    auto doc = make_monster();
    doc["drops"] = json::array({json{{"item", "a"}, {"chance", 0}},                        // 0%
                                json{{"item", "b"}, {"chance", 1.5}},                      // 100% 넘음
                                json{{"item", "c"}, {"chance", 0.5}, {"count", {3, 1}}},   // 최소 > 최대
                                json{{"item", "d"}, {"chance", 0.5}, {"count", 1.5}},      // 소수 개수
                                json{{"item", "e"}, {"chance", 0.5}, {"count", 100}},      // 99개 넘음
                                json{{"chance", 0.5}}});                                   // 아이템 없음
    const auto result = parse(doc);
    EXPECT_FALSE(result.ok());
    EXPECT_TRUE(has_error_at(result.errors, "drops[0].chance"));
    EXPECT_TRUE(has_error_at(result.errors, "drops[1].chance"));
    EXPECT_TRUE(has_error_at(result.errors, "drops[2].count"));
    EXPECT_TRUE(has_error_at(result.errors, "drops[3].count"));
    EXPECT_TRUE(has_error_at(result.errors, "drops[4].count"));
    EXPECT_TRUE(has_error_at(result.errors, "drops[5].item"));
}

TEST(MonsterLoader, RejectsTooManyOrNonListDrops) {
    auto doc = make_monster();
    doc["drops"] = json::array();
    for (int i = 0; i < 9; ++i) doc["drops"].push_back(json{{"item", "a"}, {"chance", 0.5}});  // 8줄 넘음
    EXPECT_FALSE(parse(doc).ok());
    doc["drops"] = "jelly";
    EXPECT_FALSE(parse(doc).ok());
}

}  // namespace

// ---- 공격 고르기·성남·보스 (19b) ----

namespace {

// 공격 두 개: 가까이(0~20) 하나, 멀리(20~28, 성남 전용) 하나. 성남 단계와 보스 칸도 있어요
json make_boss() {
    auto doc = make_monster();
    doc["attacks"] = json::array({json{{"path", "attacks/hop.json"}, {"max_range", 20}},
                                  json{{"path", "attacks/hop.json"}, {"min_range", 20}, {"enraged_only", true}}});
    doc["enrage"] = json{{"below_hp", 0.5}, {"speed_scale", 1.5}};
    doc["boss"] = json{{"teaches_spell", "comet_beam"}};
    return doc;
}

TEST(MonsterLoader, ReadsAttackChoicesEnrageAndBoss) {
    const auto result = parse(make_boss());
    ASSERT_TRUE(result.ok()) << wind::content::to_string(result.errors.front());
    const auto& data = *result.value;
    ASSERT_EQ(data.attacks.size(), 2u);
    ASSERT_EQ(data.attack_choices.size(), 2u);  // 공격과 같은 순서
    EXPECT_FLOAT_EQ(data.attack_choices[0].min_range, 0.0f);
    EXPECT_FLOAT_EQ(data.attack_choices[0].max_range, 20.0f);
    EXPECT_FLOAT_EQ(data.attack_choices[1].min_range, 20.0f);
    EXPECT_FLOAT_EQ(data.attack_choices[1].max_range, 0.0f);  // 0 = attack_range까지
    EXPECT_TRUE(data.attack_choices[1].enraged_only);
    ASSERT_TRUE(data.enrage.has_value());
    EXPECT_FLOAT_EQ(data.enrage->below_hp, 0.5f);
    EXPECT_FLOAT_EQ(data.enrage->speed_scale, 1.5f);
    ASSERT_TRUE(data.boss.has_value());
    EXPECT_EQ(data.boss->teaches_spell, "comet_beam");
}

TEST(MonsterLoader, PlainMonsterHasDefaultChoicesAndNoBoss) {
    const auto result = parse(make_monster());
    ASSERT_TRUE(result.ok());
    ASSERT_EQ(result.value->attack_choices.size(), 1u);  // 글자 줄도 기본 거리가 붙어요
    EXPECT_FALSE(result.value->attack_choices[0].enraged_only);
    EXPECT_FALSE(result.value->enrage.has_value());
    EXPECT_FALSE(result.value->boss.has_value());
}

TEST(MonsterLoader, RejectsBadAttackChoices) {
    auto doc = make_boss();
    doc["attacks"][0]["max_range"] = 40;  // 공격 거리 28보다 멀어요
    EXPECT_TRUE(has_error_at(parse(doc).errors, "attacks[0]"));
    doc = make_boss();
    doc["attacks"][1]["min_range"] = 28;  // 최소 = 최대(공격 거리 28): 쓸 수 있는 거리가 없어요
    EXPECT_TRUE(has_error_at(parse(doc).errors, "attacks[1]"));
    doc = make_boss();
    doc.erase("enrage");  // 성남 전용 공격인데 성남 단계가 없어요
    EXPECT_TRUE(has_error_at(parse(doc).errors, "attacks[1]"));
    doc = make_boss();
    doc["attacks"][0]["min_range"] = 5;  // 바짝 붙은 주인공에게 쓸 공격이 없어요
    EXPECT_TRUE(has_error_at(parse(doc).errors, "attacks"));
    doc = make_boss();
    doc["attacks"][0] = json{{"path", "../outside.json"}};  // 폴더 밖
    EXPECT_FALSE(parse(doc).ok());
    doc = make_boss();
    doc["attacks"][0] = 7;  // 글자도 묶음도 아니에요
    EXPECT_TRUE(has_error_at(parse(doc).errors, "attacks[0]"));
}

TEST(MonsterLoader, RejectsBadEnrageAndBoss) {
    auto doc = make_boss();
    doc["enrage"]["below_hp"] = 1.0;  // 처음부터 성나 있어요
    EXPECT_FALSE(parse(doc).ok());
    doc = make_boss();
    doc["enrage"]["speed_scale"] = 0.5;  // 느려지는 성남은 없어요
    EXPECT_FALSE(parse(doc).ok());
    doc = make_boss();
    doc["enrage"] = 3;  // 묶음이 아니에요
    EXPECT_FALSE(parse(doc).ok());
    doc = make_boss();
    doc["boss"]["teaches_spell"] = "";  // 빈 마술 id
    EXPECT_FALSE(parse(doc).ok());
    doc = make_boss();
    doc["boss"] = json::object();  // 마술 없는 보스도 돼요
    const auto result = parse(doc);
    ASSERT_TRUE(result.ok()) << wind::content::to_string(result.errors.front());
    EXPECT_TRUE(result.value->boss->teaches_spell.empty());
    EXPECT_TRUE(result.value->boss->music.empty());  // 음악·별칭·포효도 선택 (19c)
}

// 19c: 보스 음악·별칭·포효 소리를 읽고, 틀린 모양은 거절해요
TEST(MonsterLoader, ReadsBossShowFields) {
    auto doc = make_boss();
    doc["boss"]["music"] = "boss";
    doc["boss"]["epithet"] = "동굴의 주인";
    doc["boss"]["roar_sfx"] = "boss_roar";
    const auto result = parse(doc);
    ASSERT_TRUE(result.ok()) << wind::content::to_string(result.errors.front());
    EXPECT_EQ(result.value->boss->music, "boss");
    EXPECT_EQ(result.value->boss->epithet, "동굴의 주인");
    EXPECT_EQ(result.value->boss->roar_sfx, "boss_roar");
    doc["boss"]["music"] = "Boss Theme";  // 대문자·빈칸은 소리 id가 아니에요
    EXPECT_FALSE(parse(doc).ok());
    doc = make_boss();
    doc["boss"]["epithet"] = "";  // 빈 별칭
    EXPECT_FALSE(parse(doc).ok());
    doc = make_boss();
    doc["boss"]["epithet"] = std::string(65, 'a');  // 너무 길어요
    EXPECT_FALSE(parse(doc).ok());
    doc = make_boss();
    doc["boss"]["roar_sfx"] = 7;  // 글자가 아니에요
    EXPECT_FALSE(parse(doc).ok());
}

// 19b 수정 여왕: 가까우면 내려찍기, 멀면 돌진, 성나면(절반 이하) 수정 조각 3발 부채꼴. 혜성 광선을 가르쳐요.
TEST(MonsterLoader, CrystalQueenIsABossWithThreePatterns) {
    const auto queen = wind::content::load_monster_file(WIND_TEST_CONTENT_DIR, "monsters/crystal_queen.json");
    ASSERT_TRUE(queen.ok()) << wind::content::to_string(queen.errors.front());
    const auto& data = *queen.value;
    ASSERT_TRUE(data.boss.has_value());
    EXPECT_EQ(data.boss->teaches_spell, "comet_beam");
    EXPECT_EQ(data.boss->music, "boss");          // 19c 싸움 음악
    EXPECT_FALSE(data.boss->epithet.empty());     // 19c 등장 자막
    EXPECT_EQ(data.boss->roar_sfx, "boss_roar");  // 19c 포효
    EXPECT_GE(data.rune_reward, 1500);
    ASSERT_TRUE(data.enrage.has_value());
    EXPECT_FLOAT_EQ(data.enrage->below_hp, 0.5f);
    EXPECT_GT(data.enrage->speed_scale, 1.0f);
    ASSERT_EQ(data.attacks.size(), 5u);  // 내려찍기·수정 기둥·돌격·수정 조각·연속 돌격 (19d에 둘 더함)
    const auto& slam = data.attacks[0];
    EXPECT_FLOAT_EQ(slam.lunge, 0.0f);                   // 제자리 내려찍기
    EXPECT_GT(slam.hitbox.length, data.body_width * 2);  // 몸 둘레를 넓게
    EXPECT_FLOAT_EQ(data.attack_choices[0].min_range, 0.0f);
    const auto& pillars = data.attacks[1];  // 19d: 둘레 고리 기둥, 성나기 전에도 써요
    ASSERT_TRUE(pillars.ring.has_value());
    EXPECT_GT(pillars.ring->radius - pillars.ring->pillar_radius, data.body_width * 0.5f);  // 몸 바로 옆은 안전
    EXPECT_FALSE(data.attack_choices[1].enraged_only);
    const auto& charge = data.attacks[2];
    EXPECT_GT(charge.lunge, data.attack_choices[2].min_range);  // 멀리서 길게 돌진
    const auto& shards = data.attacks[3];
    ASSERT_TRUE(shards.projectile.has_value());
    EXPECT_EQ(shards.projectile->count, 3);
    EXPECT_GT(shards.projectile->spread_degrees, 0.0f);
    EXPECT_TRUE(data.attack_choices[3].enraged_only);
    const auto& chain = data.attacks[4];    // 19d: 성나면 세 번 연속 돌격
    ASSERT_TRUE(chain.chain.has_value());
    EXPECT_EQ(chain.chain->count, 3);
    EXPECT_LT(chain.chain->windup, chain.windup);
    EXPECT_TRUE(data.attack_choices[4].enraged_only);
    EXPECT_EQ(data.sprite.frame_width, 64);  // 64x64 큰 그림
}

}  // namespace
