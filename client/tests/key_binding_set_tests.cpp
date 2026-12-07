// 이 파일은 무엇을 하나요?
// 바꿀 수 있는 키 연결표(17b)를 숙제 검사해요: 기본 키, 고정 키 거절, 맞바꾸기, 비우기, 게임용 연결표.
#include "game/input/key_binding_set.hpp"

#include <gtest/gtest.h>

namespace {

using wind::engine::InputState;
using wind::engine::Key;
using wind::game::Action;
using wind::game::KeyBindingSet;
using wind::game::kKeysPerAction;
using wind::game::kRebindableActions;
using wind::game::kRebindableCount;
using wind::game::make_bindings;
using Assign = KeyBindingSet::Assign;

// 동작이 표의 몇 번째 줄인지
std::size_t row(Action action) {
    for (std::size_t i = 0; i < kRebindableCount; ++i) {
        if (kRebindableActions[i] == action) return i;
    }
    return kRebindableCount;
}

// 이 키를 이번 장에 누른 키보드
InputState pressing(Key key) {
    InputState input;
    input.begin_frame();
    input.set_key(key, true);
    return input;
}

TEST(KeyBindingSet, DefaultsMatchTheSpec) {
    const auto set = KeyBindingSet::defaults();
    EXPECT_EQ(set.key(row(Action::MoveUp), 0), Key::Up);
    EXPECT_EQ(set.key(row(Action::MoveUp), 1), Key::W);
    EXPECT_EQ(set.key(row(Action::Dodge), 2), Key::X);  // 구르기 = Space · K · X (명세 13.4)
    EXPECT_EQ(set.key(row(Action::Menu), 0), Key::Tab);
    EXPECT_EQ(set.key(row(Action::QuickSlot4), 0), Key::Num4);
    EXPECT_EQ(set.key(row(Action::Run), 1), Key::Unknown);  // 빈 칸
    for (std::size_t r = 0; r < kRebindableCount; ++r) {
        EXPECT_FALSE(set.empty(r)) << KeyBindingSet::id(r);
        EXPECT_FALSE(KeyBindingSet::id(r).empty());
    }
}

TEST(KeyBindingSet, FixedKeysCannotBePlaced) {
    auto set = KeyBindingSet::defaults();
    const auto before = set;
    for (const Key key : {Key::Escape, Key::Enter, Key::Backspace, Key::F3, Key::F12, Key::Unknown}) {
        EXPECT_EQ(set.assign(row(Action::Attack), 0, key), Assign::Reserved);
    }
    EXPECT_EQ(set.assign(kRebindableCount, 0, Key::P), Assign::Invalid);  // 없는 줄
    EXPECT_EQ(set.assign(0, kKeysPerAction, Key::P), Assign::Invalid);    // 없는 칸
    EXPECT_EQ(set, before);  // 아무것도 안 바뀌었어요
}

// 다른 동작이 쓰던 키를 넣으면 두 칸이 맞바꿔져요 (한 키는 한 칸에만)
TEST(KeyBindingSet, UsedKeySwapsWithTheOtherSlot) {
    auto set = KeyBindingSet::defaults();
    EXPECT_EQ(set.assign(row(Action::Attack), 0, Key::K), Assign::Swapped);  // K는 구르기 둘째 칸이었어요
    EXPECT_EQ(set.key(row(Action::Attack), 0), Key::K);
    EXPECT_EQ(set.key(row(Action::Dodge), 1), Key::J);  // 공격의 옛 키 J가 구르기로
    // 빈 칸에 다른 동작의 키를 넣으면 그 동작 칸이 비어요
    EXPECT_EQ(set.assign(row(Action::Run), 1, Key::Q), Assign::Swapped);
    EXPECT_EQ(set.key(row(Action::NextSpell), 0), Key::Unknown);
    EXPECT_TRUE(set.empty(row(Action::NextSpell)));
    // 새 키는 그냥 들어가요, 같은 키를 또 넣으면 그대로
    EXPECT_EQ(set.assign(row(Action::Cast), 2, Key::P), Assign::Placed);
    EXPECT_EQ(set.assign(row(Action::Cast), 2, Key::P), Assign::Placed);
    EXPECT_EQ(set.key(row(Action::Cast), 2), Key::P);
}

TEST(KeyBindingSet, ClearEmptiesOneSlot) {
    auto set = KeyBindingSet::defaults();
    set.clear(row(Action::Interact), 0);
    EXPECT_TRUE(set.empty(row(Action::Interact)));
    set.clear(kRebindableCount, 0);  // 범위 밖은 아무 일도 없어요
}

// 게임용 연결표: 정한 키 + 고정 키(확인·뒤로·Esc 메뉴·디버그), 메뉴 고르기는 화살표 + 이동 키
TEST(KeyBindingSet, MakeBindingsAddsFixedAndMenuKeys) {
    auto set = KeyBindingSet::defaults();
    ASSERT_EQ(set.assign(row(Action::MoveUp), 0, Key::I), Assign::Swapped);  // 위로 = I, W (가방은 ↑를 받아요)
    const auto b = make_bindings(set);
    EXPECT_TRUE(b.pressed(Action::MoveUp, pressing(Key::I)));
    EXPECT_FALSE(b.pressed(Action::MoveUp, pressing(Key::Up)));    // 필드에서 ↑는 이제 가방이에요
    EXPECT_TRUE(b.pressed(Action::ToggleBag, pressing(Key::Up)));
    EXPECT_TRUE(b.pressed(Action::UiUp, pressing(Key::Up)));       // 메뉴에서 ↑는 늘 위로
    EXPECT_TRUE(b.pressed(Action::UiUp, pressing(Key::W)));        // 이동 키도 따라와요
    EXPECT_TRUE(b.pressed(Action::Menu, pressing(Key::Escape)));   // Esc는 늘 메뉴
    EXPECT_TRUE(b.pressed(Action::Confirm, pressing(Key::Enter)));
    EXPECT_TRUE(b.pressed(Action::Back, pressing(Key::Escape)));
    EXPECT_TRUE(b.pressed(Action::Screenshot, pressing(Key::F12)));
}

}  // namespace
