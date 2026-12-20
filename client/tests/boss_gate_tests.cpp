// 이 파일은 무엇을 하나요?
// 안개 문(BossGate)을 숙제 검사(테스트)해요. (19b)
// - 같은 보스를 지키는 칸들이 문 하나로 묶여요
// - 주인공이 보스 쪽으로 들어오면 문 칸이 막히고 잠든 보스가 깨어나요
// - 문 칸을 밟고 있거나 아직 입구 쪽이면 닫히지 않아요
// - 보스가 쓰러지거나 주인공이 쓰러지면 열리고, 칸이 원래대로 돌아와요
// - 보스가 없으면(이미 쓰러뜨림) 언제나 열려 있어요
#include "game/world/boss_gate.hpp"

#include "game/monsters/monster.hpp"
#include "game/physics/tile_collision.hpp"

#include <gtest/gtest.h>

namespace {

using wind::engine::Vec2;
using wind::game::BossGate;
using wind::game::GateChange;
using wind::game::Monster;
using wind::game::MonsterState;

constexpr float kTile = 32.0f;

// 20x10 맵, 모두 지나갈 수 있어요. 문은 x = 5, y = 4~5, 보스 제자리는 (12, 5)
wind::world::MapData arena() {
    wind::world::MapData map;
    map.tile_size = 32;
    map.width = 20;
    map.height = 10;
    map.walkable.assign(200, 1);
    map.entities.push_back({wind::world::EntityType::Monster, "queen", {12, 5}, "monsters/q.json", {}, {}});
    map.entities.push_back({wind::world::EntityType::BossGate, "g1", {5, 4}, {}, {}, "queen"});
    map.entities.push_back({wind::world::EntityType::BossGate, "g2", {5, 5}, {}, {}, "queen"});
    return map;
}

// 잠든 보스 (스스로 알아채지 않아요)
Monster make_boss() {
    wind::combat::MonsterData data;
    data.boss = wind::combat::BossData{};
    data.attacks.resize(1);
    data.attack_range = 40.0f;
    data.wander.radius = 0.0f;
    return Monster("queen", data, {12.5f * kTile, 5.5f * kTile});
}

// 칸 (x, y) 가운데에 선 주인공의 발 상자
wind::engine::RectF hero_box(Vec2 feet) { return wind::game::body_box(feet, wind::game::BodyShape{12.0f, 6.0f}); }
Vec2 at(float tx, float ty) { return {(tx + 0.5f) * kTile, (ty + 0.5f) * kTile}; }

TEST(BossGate, GroupsTilesByBoss) {
    const auto gates = BossGate::from_map(arena());
    ASSERT_EQ(gates.size(), 1u);
    EXPECT_EQ(gates[0].boss_id(), "queen");
    EXPECT_EQ(gates[0].tiles().size(), 2u);
    EXPECT_FALSE(gates[0].closed());  // 처음엔 열려 있어요
}

TEST(BossGate, ClosesAndWakesBossWhenHeroIsInside) {
    auto map = arena();
    auto gate = BossGate::from_map(map).front();
    auto boss = make_boss();
    // 문 바깥(입구 쪽)과 문 칸 위에서는 안 닫혀요
    EXPECT_EQ(gate.update(map, &boss, at(3, 5), hero_box(at(3, 5))), GateChange::None);
    EXPECT_EQ(gate.update(map, &boss, at(5, 5), hero_box(at(5, 5))), GateChange::None);
    // 바로 문 안쪽 한 칸(6)은 아직 "한 칸 여유" 안이라 안 닫혀요
    EXPECT_EQ(gate.update(map, &boss, at(6, 5), hero_box(at(6, 5))), GateChange::None);
    EXPECT_EQ(boss.state(), MonsterState::Idle);
    // 두 칸 안쪽: 닫히고 보스가 깨어나요
    EXPECT_EQ(gate.update(map, &boss, at(7, 5), hero_box(at(7, 5))), GateChange::Closed);
    EXPECT_TRUE(gate.closed());
    EXPECT_EQ(boss.state(), MonsterState::Notice);
    EXPECT_FALSE(map.is_walkable({5, 4}));
    EXPECT_FALSE(map.is_walkable({5, 5}));
    EXPECT_TRUE(map.is_walkable({5, 6}));  // 문이 아닌 칸은 그대로
}

TEST(BossGate, OpensWhenBossFallsAndRestoresTiles) {
    auto map = arena();
    map.walkable[map.index_of({5, 4})] = 0;  // 원래 막힌 칸이었다면 열린 뒤에도 막혀 있어야 해요
    auto gate = BossGate::from_map(map).front();
    auto boss = make_boss();
    ASSERT_EQ(gate.update(map, &boss, at(9, 5), hero_box(at(9, 5))), GateChange::Closed);
    EXPECT_EQ(gate.update(map, &boss, at(9, 5), hero_box(at(9, 5))), GateChange::None);  // 싸우는 중
    (void)boss.take_damage(boss.max_hp());  // 보스 쓰러짐
    EXPECT_EQ(gate.update(map, &boss, at(9, 5), hero_box(at(9, 5))), GateChange::Opened);
    EXPECT_FALSE(gate.closed());
    EXPECT_FALSE(map.is_walkable({5, 4}));  // 원래 값
    EXPECT_TRUE(map.is_walkable({5, 5}));
    // 쓰러진 보스로는 다시 닫히지 않아요
    EXPECT_EQ(gate.update(map, &boss, at(9, 5), hero_box(at(9, 5))), GateChange::None);
}

TEST(BossGate, OpensWhenHeroFalls) {
    auto map = arena();
    auto gate = BossGate::from_map(map).front();
    auto boss = make_boss();
    ASSERT_EQ(gate.update(map, &boss, at(9, 5), hero_box(at(9, 5))), GateChange::Closed);
    EXPECT_EQ(gate.update(map, &boss, std::nullopt, hero_box(at(9, 5))), GateChange::Opened);
    EXPECT_TRUE(map.is_walkable({5, 5}));
}

TEST(BossGate, StaysOpenWithoutBoss) {
    auto map = arena();
    auto gate = BossGate::from_map(map).front();
    EXPECT_EQ(gate.update(map, nullptr, at(11, 5), hero_box(at(11, 5))), GateChange::None);  // 이미 쓰러뜨린 보스
    EXPECT_FALSE(gate.closed());
    EXPECT_TRUE(map.is_walkable({5, 5}));
}

}  // namespace
