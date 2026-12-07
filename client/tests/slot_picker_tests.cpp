// 이 파일은 무엇을 하나요?
// 타이틀 슬롯 고르기 규칙(17a)을 숙제 검사(테스트)해요:
// 이어하기는 빈·새 버전 슬롯을 거절, 새 게임은 저장이 있으면 덮어쓰기를 한 번 더 묻고, 새 버전은 덮어쓰지 않아요.
#include "game/ui/slot_picker.hpp"

#include <gtest/gtest.h>

namespace {

using wind::game::MenuInput;
using wind::game::SlotPicker;
using wind::game::SlotSummary;
using Kind = SlotPicker::Result::Kind;
using State = SlotSummary::State;

// 슬롯 1 = 저장(100초), 2 = 비어 있음, 3 = 새 버전
std::array<SlotSummary, 3> mixed_slots() {
    SlotSummary one{1, State::Ready, "나비", 3, "maps/test_meadow.json", 60.0, 100};
    SlotSummary two{2, State::Empty, "", 0, "", 0.0, 0};
    SlotSummary three{3, State::TooNew, "", 0, "", 0.0, 0};
    return {one, two, three};
}

TEST(SlotPicker, ContinueStartsOnTheLatestSaveAndRefusesEmptySlots) {
    auto slots = mixed_slots();
    slots[1] = {2, State::Ready, "호랑", 5, "maps/test_cave.json", 90.0, 300};  // 더 최근
    SlotPicker picker(SlotPicker::Purpose::Continue, slots);
    EXPECT_EQ(picker.cursor(), 1u);
    EXPECT_EQ(picker.handle(MenuInput::Confirm).slot, 2);

    SlotPicker other(SlotPicker::Purpose::Continue, mixed_slots());
    EXPECT_EQ(other.cursor(), 0u);
    (void)other.handle(MenuInput::Down);  // 빈 슬롯 2
    EXPECT_EQ(other.handle(MenuInput::Confirm).kind, Kind::Denied);
    (void)other.handle(MenuInput::Down);  // 새 버전 슬롯 3
    EXPECT_EQ(other.handle(MenuInput::Confirm).kind, Kind::Denied);
    EXPECT_EQ(other.denied_count(), 2u);
}

TEST(SlotPicker, NewGameStartsOnTheFirstEmptySlot) {
    SlotPicker picker(SlotPicker::Purpose::NewGame, mixed_slots());
    EXPECT_EQ(picker.cursor(), 1u);
    const auto result = picker.handle(MenuInput::Confirm);
    EXPECT_EQ(result.kind, Kind::Chosen);
    EXPECT_EQ(result.slot, 2);
}

TEST(SlotPicker, NewGameAsksBeforeOverwritingASave) {
    SlotPicker picker(SlotPicker::Purpose::NewGame, mixed_slots());
    (void)picker.handle(MenuInput::Up);  // 저장이 있는 슬롯 1
    EXPECT_EQ(picker.handle(MenuInput::Confirm).kind, Kind::None);
    EXPECT_TRUE(picker.confirming_overwrite());
    (void)picker.handle(MenuInput::Down);  // 묻는 중에는 커서가 안 움직여요
    EXPECT_EQ(picker.cursor(), 0u);
    EXPECT_EQ(picker.handle(MenuInput::Back).kind, Kind::None);  // Esc: 묻기만 그만둬요
    EXPECT_FALSE(picker.confirming_overwrite());
    (void)picker.handle(MenuInput::Confirm);
    const auto result = picker.handle(MenuInput::Confirm);  // 덮어쓰기
    EXPECT_EQ(result.kind, Kind::Chosen);
    EXPECT_EQ(result.slot, 1);
}

TEST(SlotPicker, NewGameNeverOverwritesANewerVersionSave) {
    SlotPicker picker(SlotPicker::Purpose::NewGame, mixed_slots());
    (void)picker.handle(MenuInput::Down);  // 슬롯 3
    EXPECT_FALSE(picker.selectable(2));
    EXPECT_EQ(picker.handle(MenuInput::Confirm).kind, Kind::Denied);
    EXPECT_FALSE(picker.confirming_overwrite());
}

TEST(SlotPicker, BackLeavesAndCursorWraps) {
    SlotPicker picker(SlotPicker::Purpose::Continue, mixed_slots());
    (void)picker.handle(MenuInput::Up);  // 처음에서 위 = 끝
    EXPECT_EQ(picker.cursor(), 2u);
    EXPECT_EQ(picker.handle(MenuInput::Back).kind, Kind::Cancel);
}

}  // namespace
