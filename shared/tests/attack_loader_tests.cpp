// 이 파일은 무엇을 하나요?
// 공격 데이터 파일 검사가 맞게 동작하는지 숙제 검사(테스트)를 해요. (명세 9.2)
#include "wind/content/attack_loader.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <string_view>

namespace {

using nlohmann::json;
using wind::content::parse_attack;

bool has_error_at(const std::vector<wind::content::ContentError>& errors, std::string_view field) {
    return std::ranges::any_of(errors, [field](const auto& e) { return e.field == field; });
}

json make_doc() {
    return json{{"schema_version", 1},
                {"id", "slash"},
                {"windup", 0.08},
                {"active", 0.10},
                {"recovery", 0.18},
                {"cancel_window", {0.18, 0.36}},
                {"hitbox", {{"offset", {18, -8}}, {"size", {28, 24}}}},
                {"power", 1.0},
                {"knockback", 90},
                {"hitstop", 0.06},
                {"shake", 0.25}};
}

TEST(AttackLoader, ParsesValidAttack) {
    auto doc = make_doc();
    doc["fx"] = "fx\\slash.json";
    doc["next_combo"] = "slash_2";
    doc["mp_cost"] = 3;
    const auto result = parse_attack(doc, "attacks/a.json");
    ASSERT_TRUE(result.ok()) << wind::content::to_string(result.errors.front());
    const auto& a = *result.value;
    EXPECT_EQ(a.id, "slash");
    EXPECT_FLOAT_EQ(a.windup, 0.08f);
    EXPECT_FLOAT_EQ(a.cancel_start, 0.18f);
    EXPECT_FLOAT_EQ(a.cancel_end, 0.36f);
    EXPECT_FLOAT_EQ(a.hitbox.forward, 18.0f);
    EXPECT_FLOAT_EQ(a.hitbox.lift, -8.0f);
    EXPECT_FLOAT_EQ(a.hitbox.length, 28.0f);
    EXPECT_FLOAT_EQ(a.hitbox.width, 24.0f);
    EXPECT_NEAR(a.total_seconds(), 0.36f, 1e-6f);
    EXPECT_EQ(a.fx, "fx/slash.json");  // "\\"는 "/"로 정리
    EXPECT_EQ(a.next_combo, "slash_2");
    EXPECT_EQ(a.mp_cost, 3);
    EXPECT_FALSE(a.sfx.has_value());
}

// 선택 칸이 없으면 기본값 (MP 0, 효과 없음, 다음 콤보 없음)
TEST(AttackLoader, OptionalFieldsDefault) {
    const auto result = parse_attack(make_doc(), "a.json");
    ASSERT_TRUE(result.ok());
    EXPECT_EQ(result.value->mp_cost, 0);
    EXPECT_FALSE(result.value->fx.has_value());
    EXPECT_FALSE(result.value->next_combo.has_value());
    EXPECT_FALSE(result.value->projectile.has_value());
}

// 날아가는 공격 칸(9.2 projectile): 맞으면 읽히고, 틀리면 공격 전체가 거절돼요.
TEST(AttackLoader, ReadsOptionalProjectile) {
    auto doc = make_doc();
    doc["projectile"] = {{"speed", 200}, {"range", 160}, {"size", {8, 8}}};
    const auto result = parse_attack(doc, "a.json");
    ASSERT_TRUE(result.ok()) << wind::content::to_string(result.errors.front());
    ASSERT_TRUE(result.value->projectile.has_value());
    EXPECT_FLOAT_EQ(result.value->projectile->speed, 200.0f);
    EXPECT_FLOAT_EQ(result.value->projectile->height, 8.0f);
    EXPECT_EQ(result.value->projectile->count, 1);

    auto missing_range = make_doc();
    missing_range["projectile"] = {{"speed", 200}, {"size", {8, 8}}};
    EXPECT_TRUE(has_error_at(parse_attack(missing_range, "a.json").errors, "projectile.range"));

    auto wild = make_doc();
    wild["projectile"] = {{"speed", 200}, {"range", 160}, {"size", {8, 8}}, {"homing", 2}};
    EXPECT_TRUE(has_error_at(parse_attack(wild, "a.json").errors, "projectile.homing"));
}

// 판정 0초, 음수 시간, 범위 밖 숫자는 거절해요.
// 덮치기 거리 lunge (선택, 11b): 없으면 0, 있으면 0~256 픽셀
TEST(AttackLoader, ReadsOptionalLunge) {
    EXPECT_FLOAT_EQ(parse_attack(make_doc(), "a.json").value->lunge, 0.0f);  // 없으면 제자리 공격
    auto doc = make_doc();
    doc["lunge"] = 44;
    const auto result = parse_attack(doc, "a.json");
    ASSERT_TRUE(result.ok());
    EXPECT_FLOAT_EQ(result.value->lunge, 44.0f);
    doc["lunge"] = 300;  // 너무 멀어요
    const auto bad = parse_attack(doc, "a.json");
    EXPECT_FALSE(bad.ok());
    EXPECT_TRUE(has_error_at(bad.errors, "lunge"));
}

TEST(AttackLoader, RejectsBadTimes) {
    auto zero_active = make_doc();
    zero_active["active"] = 0;
    EXPECT_TRUE(has_error_at(parse_attack(zero_active, "a.json").errors, "active"));

    auto negative = make_doc();
    negative["windup"] = -0.1;
    EXPECT_TRUE(has_error_at(parse_attack(negative, "a.json").errors, "windup"));

    auto strong = make_doc();
    strong["power"] = 99;
    EXPECT_TRUE(has_error_at(parse_attack(strong, "a.json").errors, "power"));
}

// 취소 구간은 공격이 끝나기 전에 있어야 하고, 시작 <= 끝이어야 해요.
TEST(AttackLoader, CancelWindowMustFitTheAttack) {
    auto late = make_doc();
    late["cancel_window"] = {0.2, 0.5};  // 공격은 0.36초에 끝나요
    EXPECT_TRUE(has_error_at(parse_attack(late, "a.json").errors, "cancel_window"));

    auto backwards = make_doc();
    backwards["cancel_window"] = {0.3, 0.1};
    EXPECT_TRUE(has_error_at(parse_attack(backwards, "a.json").errors, "cancel_window"));
}

// 히트박스는 숫자 두 개씩, 크기는 1 이상이어야 해요.
TEST(AttackLoader, RejectsBadHitbox) {
    auto tiny = make_doc();
    tiny["hitbox"]["size"] = {0, 24};
    EXPECT_TRUE(has_error_at(parse_attack(tiny, "a.json").errors, "hitbox.size"));

    auto three = make_doc();
    three["hitbox"]["offset"] = {1, 2, 3};
    EXPECT_TRUE(has_error_at(parse_attack(three, "a.json").errors, "hitbox.offset"));

    auto missing = make_doc();
    missing.erase("hitbox");
    EXPECT_TRUE(has_error_at(parse_attack(missing, "a.json").errors, "hitbox"));
}

// 휘두름·맞힘 소리 id (17d)
TEST(AttackLoader, ParsesSoundIds) {
    auto doc = make_doc();
    doc["sfx"] = "swing_light";
    doc["hit_sfx"] = "hit";
    const auto result = parse_attack(doc, "a.json");
    ASSERT_TRUE(result.ok());
    EXPECT_EQ(result.value->sfx, std::optional<std::string>{"swing_light"});
    EXPECT_EQ(result.value->hit_sfx, std::optional<std::string>{"hit"});

    doc["hit_sfx"] = "HIT!";
    EXPECT_TRUE(has_error_at(parse_attack(doc, "a.json").errors, "hit_sfx"));
}

// 콘텐츠 폴더 밖 효과 파일, 음수 MP, 모르는 양식 버전은 거절해요.
TEST(AttackLoader, RejectsUnsafeOrUnknown) {
    auto escape = make_doc();
    escape["sfx"] = "../../secret.wav";
    EXPECT_TRUE(has_error_at(parse_attack(escape, "a.json").errors, "sfx"));

    auto mp = make_doc();
    mp["mp_cost"] = -1;
    EXPECT_TRUE(has_error_at(parse_attack(mp, "a.json").errors, "mp_cost"));

    auto version = make_doc();
    version["schema_version"] = 2;
    EXPECT_TRUE(has_error_at(parse_attack(version, "a.json").errors, "schema_version"));

    EXPECT_FALSE(parse_attack(json::array(), "a.json").ok());
}

}  // namespace

// 19d: 연속 공격(chain) 칸
TEST(AttackLoader, ReadsChain) {
    auto doc = make_doc();
    doc["chain"] = {{"count", 3}, {"windup", 0.35}};
    const auto result = parse_attack(doc, "attacks/a.json");
    ASSERT_TRUE(result.ok()) << wind::content::to_string(result.errors.front());
    ASSERT_TRUE(result.value->chain.has_value());
    EXPECT_EQ(result.value->chain->count, 3);
    EXPECT_FLOAT_EQ(result.value->chain->windup, 0.35f);
    EXPECT_FALSE(parse_attack(make_doc(), "attacks/a.json").value->chain.has_value());  // 없으면 한 번만

    for (const json& bad : {json{{"count", 1}, {"windup", 0.3}},     // 한 번은 chain이 아니에요
                            json{{"count", 6}, {"windup", 0.3}},     // 너무 많아요
                            json{{"count", 3}, {"windup", 0.0}},     // 예고 없이 덮치면 못 피해요
                            json{{"count", 3}}}) {                   // 예고 칸이 없어요
        doc["chain"] = bad;
        const auto rejected = parse_attack(doc, "attacks/a.json");
        EXPECT_FALSE(rejected.ok()) << bad.dump();
    }
}

// 19d: 기둥 고리(ring) 칸
TEST(AttackLoader, ReadsRing) {
    auto doc = make_doc();
    doc["ring"] = {{"count", 8}, {"radius", 64}, {"pillar_radius", 16}, {"burst_fx", "fx/pillar.json"}};
    const auto result = parse_attack(doc, "attacks/a.json");
    ASSERT_TRUE(result.ok()) << wind::content::to_string(result.errors.front());
    const auto& ring = *result.value->ring;
    EXPECT_EQ(ring.count, 8);
    EXPECT_FLOAT_EQ(ring.radius, 64.0f);
    EXPECT_FLOAT_EQ(ring.pillar_radius, 16.0f);
    EXPECT_EQ(ring.burst_fx, "fx/pillar.json");

    for (const json& bad : {json{{"count", 0}, {"radius", 64}, {"pillar_radius", 16}},
                            json{{"count", 17}, {"radius", 64}, {"pillar_radius", 16}},
                            json{{"count", 8}, {"radius", 300}, {"pillar_radius", 16}},
                            json{{"count", 8}, {"radius", 64}, {"pillar_radius", 1}},
                            json{{"count", 8}, {"radius", 64}, {"pillar_radius", 16}, {"burst_fx", "../x.json"}}}) {
        doc["ring"] = bad;
        EXPECT_FALSE(parse_attack(doc, "attacks/a.json").ok()) << bad.dump();
    }
}

// 기둥 고리는 날아가기·덮치기·이어 하기와 함께 쓸 수 없어요 (판정이 둘이 되지 않게)
TEST(AttackLoader, RingStandsAlone) {
    const json ring{{"count", 8}, {"radius", 64}, {"pillar_radius", 16}};
    auto with_lunge = make_doc();
    with_lunge["ring"] = ring;
    with_lunge["lunge"] = 40;
    const auto lunged = parse_attack(with_lunge, "attacks/a.json");
    EXPECT_FALSE(lunged.ok());
    EXPECT_TRUE(has_error_at(lunged.errors, "ring"));
    auto with_chain = make_doc();
    with_chain["ring"] = ring;
    with_chain["chain"] = {{"count", 2}, {"windup", 0.3}};
    EXPECT_FALSE(parse_attack(with_chain, "attacks/a.json").ok());
    auto with_shot = make_doc();
    with_shot["ring"] = ring;
    with_shot["projectile"] = {{"speed", 100}, {"range", 100}, {"size", {4, 4}}};
    EXPECT_FALSE(parse_attack(with_shot, "attacks/a.json").ok());
}
