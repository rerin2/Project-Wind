// 이 파일은 무엇을 하나요?
// 필드의 보스 싸움(FieldBoss)을 숙제 검사(테스트)해요. (19c)
// - 보스 방에 들어서면 싸움 시작: 등장 장면이 틀어지고 보스 곡
// - 보스가 쓰러지면 "보스가 쓰러짐"을 알리고(슬로모션·흔들림용) 문이 열려요
// - 주인공이 쓰러지면 문이 열리지만 "보스가 쓰러짐"은 아니에요
// - 카메라·줌이 볼 보스 몸 가운데는 발에서 그림 발 높이의 절반 위예요
#include "game/states/field_boss.hpp"

#include "game/monsters/monster.hpp"
#include "game/physics/tile_collision.hpp"

#include "wind/world/map.hpp"

#include <vector>

#include <gtest/gtest.h>

namespace {

using wind::engine::Vec2;
using wind::game::FieldBoss;
using wind::game::Monster;

constexpr float kTile = 32.0f;

// 20x10 맵, 문은 x = 5, 보스 제자리는 (12, 5) (boss_gate_tests와 같아요)
wind::world::MapData arena() {
    wind::world::MapData map;
    map.tile_size = 32;
    map.width = 20;
    map.height = 10;
    map.walkable.assign(200, 1);
    map.entities.push_back({wind::world::EntityType::Monster, "queen", {12, 5}, "monsters/q.json", {}, {}});
    map.entities.push_back({wind::world::EntityType::BossGate, "g1", {5, 5}, {}, {}, "queen"});
    return map;
}

std::vector<Monster> make_boss() {
    wind::combat::MonsterData data;
    data.name = "여왕";
    data.max_hp = 50;
    data.boss = wind::combat::BossData{"", "boss", "", ""};
    data.attacks.resize(1);
    data.attack_range = 40.0f;
    data.sprite.origin_y = 58;
    std::vector<Monster> monsters;
    monsters.emplace_back("queen", data, Vec2{12.5f * kTile, 5.5f * kTile});
    return monsters;
}

Vec2 at(float tx, float ty) { return {(tx + 0.5f) * kTile, (ty + 0.5f) * kTile}; }
wind::engine::RectF box(Vec2 feet) { return wind::game::body_box(feet, wind::game::BodyShape{12.0f, 6.0f}); }

struct Arena {
    wind::world::MapData map = arena();
    std::vector<Monster> monsters = make_boss();
    FieldBoss boss{map};
    FieldBoss::MonsterLookup find = [this](std::string_view id) -> Monster* {
        for (auto& m : monsters) {
            if (m.name() == id) return &m;
        }
        return nullptr;
    };
};

TEST(FieldBoss, EnteringStartsTheFightAndIntro) {
    Arena a;
    EXPECT_FALSE(a.boss.step(a.map, a.find, at(3, 5), box(at(3, 5))).fight_started);  // 아직 문 밖
    const auto step = a.boss.step(a.map, a.find, at(8, 5), box(at(8, 5)));
    EXPECT_TRUE(step.fight_started);
    EXPECT_TRUE(a.boss.show().intro_playing());
    EXPECT_EQ(a.boss.show().music("cave"), "boss");
    EXPECT_EQ(a.boss.boss(a.monsters), &a.monsters.front());
}

TEST(FieldBoss, BossFallingIsReportedOnce) {
    Arena a;
    (void)a.boss.step(a.map, a.find, at(8, 5), box(at(8, 5)));
    (void)a.monsters.front().take_damage(50);
    const auto step = a.boss.step(a.map, a.find, at(8, 5), box(at(8, 5)));
    EXPECT_TRUE(step.boss_fell);
    EXPECT_FALSE(a.boss.show().fighting());
    EXPECT_FALSE(a.boss.step(a.map, a.find, at(8, 5), box(at(8, 5))).boss_fell);  // 한 번만
}

TEST(FieldBoss, HeroFallingIsNotABossFall) {
    Arena a;
    (void)a.boss.step(a.map, a.find, at(8, 5), box(at(8, 5)));
    const auto step = a.boss.step(a.map, a.find, std::nullopt, box(at(8, 5)));  // 주인공이 쓰러졌어요
    EXPECT_FALSE(step.boss_fell);
    EXPECT_FALSE(a.boss.show().fighting());
}

TEST(FieldBoss, BodyIsHalfTheSpriteAboveTheFeet) {
    Arena a;
    EXPECT_FALSE(a.boss.boss_body(a.monsters, 1.0f).has_value());  // 싸우기 전에는 없어요
    (void)a.boss.step(a.map, a.find, at(8, 5), box(at(8, 5)));
    const auto body = a.boss.boss_body(a.monsters, 1.0f);
    ASSERT_TRUE(body.has_value());
    EXPECT_FLOAT_EQ(body->y, 5.5f * kTile - 29.0f);
    EXPECT_TRUE(a.boss.light(a.monsters, 1.0f).has_value());
}

}  // namespace
