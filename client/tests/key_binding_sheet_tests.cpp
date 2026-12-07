// 이 파일은 무엇을 하나요?
// 키 설정 표(17b)를 숙제 검사해요: 칸 옮기기, 기다리기, 고정 키 거절, Esc 그만두기, Backspace 비우기, 맞바꾸기.
#include "game/ui/key_binding_sheet.hpp"

#include <gtest/gtest.h>

namespace {

using wind::engine::Key;
using wind::game::KeyBindingSet;
using wind::game::KeyBindingSheet;
using wind::game::kKeysPerAction;
using wind::game::kRebindableCount;
using wind::game::SettingsInput;

TEST(KeyBindingSheet, CursorWrapsRowsButNotSlots) {
    KeyBindingSheet sheet;
    auto keys = KeyBindingSet::defaults();
    (void)sheet.handle(SettingsInput::Up, keys);  // 맨 위에서 맨 아래로
    EXPECT_EQ(sheet.row(), kRebindableCount - 1);
    (void)sheet.handle(SettingsInput::Down, keys);
    EXPECT_EQ(sheet.row(), 0u);
    (void)sheet.handle(SettingsInput::Left, keys);  // 칸은 돌지 않아요
    EXPECT_EQ(sheet.slot(), 0u);
    for (int i = 0; i < 5; ++i) (void)sheet.handle(SettingsInput::Right, keys);
    EXPECT_EQ(sheet.slot(), kKeysPerAction - 1);
    EXPECT_TRUE(sheet.handle(SettingsInput::Back, keys));  // Esc = 표 떠나기
}

TEST(KeyBindingSheet, WaitingTakesTheNextKey) {
    KeyBindingSheet sheet;
    auto keys = KeyBindingSet::defaults();
    sheet.capture(Key::P, keys);  // 기다리지 않을 때는 무시
    EXPECT_EQ(keys, KeyBindingSet::defaults());
    (void)sheet.handle(SettingsInput::Confirm, keys);
    ASSERT_TRUE(sheet.waiting());
    sheet.capture(Key::Unknown, keys);  // 아무 키도 안 눌린 장
    EXPECT_TRUE(sheet.waiting());
    sheet.capture(Key::F5, keys);  // 고정 키: 거절, 계속 기다려요
    EXPECT_TRUE(sheet.waiting());
    EXPECT_EQ(sheet.refused_count(), 1);
    sheet.capture(Key::P, keys);
    EXPECT_FALSE(sheet.waiting());
    EXPECT_EQ(keys.key(0, 0), Key::P);
}

TEST(KeyBindingSheet, EscCancelsAndBackspaceClears) {
    KeyBindingSheet sheet;
    auto keys = KeyBindingSet::defaults();
    (void)sheet.handle(SettingsInput::Confirm, keys);
    sheet.capture(Key::Escape, keys);  // 그만두기: 칸은 그대로
    EXPECT_FALSE(sheet.waiting());
    EXPECT_EQ(keys.key(0, 0), Key::Up);
    (void)sheet.handle(SettingsInput::Confirm, keys);
    sheet.capture(Key::Backspace, keys);  // 기다리는 중 Backspace = 비우기
    EXPECT_EQ(keys.key(0, 0), Key::Unknown);
    (void)sheet.handle(SettingsInput::Right, keys);
    (void)sheet.handle(SettingsInput::Clear, keys);  // 기다리지 않을 때 Backspace = 비우기
    EXPECT_TRUE(keys.empty(0));
}

TEST(KeyBindingSheet, UsedKeyCountsASwap) {
    KeyBindingSheet sheet;
    auto keys = KeyBindingSet::defaults();
    (void)sheet.handle(SettingsInput::Confirm, keys);
    sheet.capture(Key::S, keys);  // S는 아래로 가기 둘째 칸
    EXPECT_EQ(sheet.swapped_count(), 1);
    EXPECT_EQ(keys.key(0, 0), Key::S);
    EXPECT_EQ(keys.key(1, 1), Key::Up);
}

}  // namespace
