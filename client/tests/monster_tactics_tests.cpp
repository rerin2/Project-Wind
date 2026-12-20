// 이 파일은 무엇을 하나요?
// 몬스터 공격 고르기와 성남 단계(monster_tactics)를 숙제 검사(테스트)해요. (19b)
// - 거리에 맞는 공격만 골라요 (가까우면 내려찍기, 멀면 돌진)
// - 성남 전용 공격은 HP가 기준 이하일 때만 나와요
// - 맞는 공격이 하나뿐이면 주사위를 굴리지 않아요 (예전 몬스터의 주사위 순서가 그대로)
// - 맞는 공격이 없으면 nullopt (더 다가가요)
#include "game/monsters/monster_tactics.hpp"

#include "game/combat/combat_random.hpp"

#include <gtest/gtest.h>

#include <set>

namespace {

using wind::game::CombatRandom;
using wind::game::choose_attack;

// 공격 셋: 0번 가까이(0~60), 1번 멀리(60~), 2번 멀리 성남 전용. 공격 거리 220, 절반 이하에서 1.5배
wind::combat::MonsterData queen_like() {
    wind::combat::MonsterData data;
    data.max_hp = 400;
    data.attack_range = 220.0f;
    data.attacks.resize(3);
    data.attack_choices = {{0.0f, 60.0f, false}, {60.0f, 0.0f, false}, {60.0f, 0.0f, true}};
    data.enrage = wind::combat::EnrageData{0.5f, 1.5f};
    return data;
}

TEST(MonsterTactics, PicksAttackByDistance) {
    const auto data = queen_like();
    CombatRandom random(3);
    EXPECT_EQ(choose_attack(data, 30.0f, false, random), 0u);   // 가까이: 내려찍기
    EXPECT_EQ(choose_attack(data, 150.0f, false, random), 1u);  // 멀리: 돌진 (성남 전엔 이것뿐)
    EXPECT_FALSE(choose_attack(data, 240.0f, false, random).has_value());  // 공격 거리 밖: 다가가요
}

TEST(MonsterTactics, EnragedOnlyAttackAppearsWhenEnraged) {
    const auto data = queen_like();
    CombatRandom random(5);
    std::set<std::size_t> seen;
    for (int i = 0; i < 50; ++i) seen.insert(*choose_attack(data, 150.0f, true, random));
    EXPECT_EQ(seen, (std::set<std::size_t>{1u, 2u}));  // 성나면 돌진과 수정 조각이 섞여 나와요
    EXPECT_EQ(choose_attack(data, 30.0f, true, random), 0u);  // 가까우면 여전히 내려찍기
}

TEST(MonsterTactics, SingleChoiceDoesNotRollTheDice) {
    const auto data = queen_like();
    CombatRandom used(9);
    CombatRandom untouched(9);
    (void)choose_attack(data, 30.0f, false, used);  // 쓸 공격이 하나뿐
    EXPECT_EQ(used.next_unit(), untouched.next_unit());  // 주사위가 그대로예요
}

TEST(MonsterTactics, PlainMonsterUsesItsOnlyAttackWithinRange) {
    wind::combat::MonsterData slime;  // attack_choices가 비었으면 기본값 (0 ~ attack_range)
    slime.attack_range = 28.0f;
    slime.attacks.resize(1);
    CombatRandom random(1);
    EXPECT_EQ(choose_attack(slime, 10.0f, false, random), 0u);
    EXPECT_FALSE(choose_attack(slime, 29.0f, false, random).has_value());
    slime.attacks.clear();  // 공격이 없으면 언제나 없음
    EXPECT_FALSE(choose_attack(slime, 10.0f, false, random).has_value());
}

TEST(MonsterTactics, EnragesAtHalfHpAndSpeedsUp) {
    const auto data = queen_like();
    EXPECT_FALSE(wind::game::monster_enraged(data, 201));
    EXPECT_TRUE(wind::game::monster_enraged(data, 200));  // 400의 절반
    EXPECT_FLOAT_EQ(wind::game::monster_tempo(data, false), 1.0f);
    EXPECT_FLOAT_EQ(wind::game::monster_tempo(data, true), 1.5f);
    wind::combat::MonsterData calm;  // 성남 단계가 없으면 HP가 1이어도 안 성나요
    EXPECT_FALSE(wind::game::monster_enraged(calm, 1));
    EXPECT_FLOAT_EQ(wind::game::monster_tempo(calm, true), 1.0f);
}

}  // namespace
