// 이 파일은 무엇을 하나요?
// 말 걸기(FieldTalk, 18a)를 숙제 검사해요.
// - 가까운 사람만, 둘이 가까우면 더 가까운 사람에게 말을 걸어요
// - 말을 걸면 주인공이 멈춰서 그쪽을 보고, 끝날 때까지 움직이지도 맞지도 않아요
// - 공격 중이거나 쓰러졌으면 말을 걸 수 없어요
#include "game/states/field_talk.hpp"

#include "game/entities/player_motion.hpp"

#include <gtest/gtest.h>

using wind::engine::Vec2;
using wind::game::CharacterState;
using wind::game::FieldTalk;
using wind::game::Npc;
using wind::game::PlayerMotion;

namespace {

constexpr double kDt = 1.0 / 60.0;

wind::world::MapData open_map() {
    wind::world::MapData map;
    map.tile_size = 32;
    map.width = 40;
    map.height = 20;
    map.walkable.assign(static_cast<std::size_t>(40 * 20), 1);
    return map;
}

PlayerMotion make_player(Vec2 feet) {
    return PlayerMotion(feet, wind::world::Direction::Right, wind::game::MovementTuning{},
                        wind::game::StaminaTuning{}, 0.15);
}

FieldTalk two_people() {
    return FieldTalk({Npc{"left", {}, {}, {100.0f, 200.0f}}, Npc{"right", {}, {}, {160.0f, 200.0f}}});
}

}  // namespace

TEST(FieldTalk, FindsNearestInRange) {
    const auto talk = two_people();
    EXPECT_EQ(talk.nearest(make_player({125.0f, 200.0f})), 0u);
    EXPECT_EQ(talk.nearest(make_player({140.0f, 200.0f})), 1u);
    EXPECT_FALSE(talk.nearest(make_player({400.0f, 200.0f})).has_value());
}

TEST(FieldTalk, TalkingFacesPersonAndStopsHero) {
    const auto map = open_map();
    auto talk = two_people();
    auto player = make_player({130.0f, 225.0f});
    for (int i = 0; i < 2; ++i) player.step(kDt, {0.0f, -1.0f}, false, map);  // 걸어오다가
    talk.press_interact();
    talk.step(player);
    const Npc* npc = talk.take_request();
    ASSERT_NE(npc, nullptr);
    EXPECT_EQ(talk.take_request(), nullptr);  // 요청은 한 번만
    EXPECT_EQ(player.state(), CharacterState::InDialogue);
    EXPECT_FALSE(talk.nearest(player).has_value());  // 대화 중에는 안내가 없어요

    const Vec2 stopped = player.mover().feet();
    for (int i = 0; i < 30; ++i) player.step(kDt, {1.0f, 0.0f}, false, map);
    EXPECT_EQ(player.mover().feet(), stopped);  // 방향키를 눌러도 가만히
    EXPECT_FALSE(player.can_be_hit());

    player.end_talk();
    player.step(kDt, {1.0f, 0.0f}, false, map);
    EXPECT_GT(player.mover().feet().x, stopped.x);
}

TEST(FieldTalk, FacesTowardPerson) {
    auto talk = two_people();
    auto player = make_player({125.0f, 200.0f});  // 처음엔 오른쪽을 봐요. 가까운 사람은 왼쪽에 있어요
    talk.press_interact();
    talk.step(player);
    const Npc* npc = talk.take_request();
    ASSERT_NE(npc, nullptr);
    EXPECT_EQ(npc->id, "left");
    EXPECT_EQ(player.mover().facing(), wind::world::Direction::Left);
}

TEST(FieldTalk, FarAwayDoesNothing) {
    auto talk = two_people();
    auto player = make_player({400.0f, 200.0f});
    talk.press_interact();
    talk.step(player);
    EXPECT_EQ(talk.take_request(), nullptr);
    EXPECT_NE(player.state(), CharacterState::InDialogue);
}

TEST(FieldTalk, CannotTalkWhileDodging) {
    const auto map = open_map();
    auto talk = two_people();
    auto player = make_player({125.0f, 215.0f});
    player.press_dodge();
    player.step(kDt, {1.0f, 0.0f}, false, map);
    ASSERT_EQ(player.state(), CharacterState::Dodging);
    talk.press_interact();
    talk.step(player);
    EXPECT_EQ(talk.take_request(), nullptr);
    EXPECT_EQ(player.state(), CharacterState::Dodging);  // 구르기는 끊기지 않아요
}
