// 이 파일은 무엇을 하나요?
// 설정 화면 규칙(17b)을 숙제 검사해요: 값 바꾸기·범위, 전체 화면이면 배율 흐림, 적용, 취소 확인, 기본값, 키 설정 표.
#include "game/ui/settings_menu.hpp"

#include <gtest/gtest.h>

namespace {

using wind::engine::Key;
using wind::game::GameSettings;
using wind::game::SettingsInput;
using wind::game::SettingsMenu;
using wind::game::WindowMode;
using Row = SettingsMenu::Row;
using Page = SettingsMenu::Page;
using Result = SettingsMenu::Result;

// row 줄로 내려가요 (첫 줄에서 시작한다고 보고)
void go_to(SettingsMenu& menu, Row row) {
    for (int i = 0; i < 20 && menu.current() != row; ++i) (void)menu.handle(SettingsInput::Down);
    ASSERT_EQ(menu.current(), row);
}

TEST(SettingsMenu, ValuesChangeOnlyTheDraftAndStayInRange) {
    SettingsMenu menu(GameSettings{}, 3);
    EXPECT_EQ(menu.current(), Row::WindowMode);
    go_to(menu, Row::WindowScale);
    for (int i = 0; i < 5; ++i) (void)menu.handle(SettingsInput::Right);
    EXPECT_EQ(menu.draft().window_scale, 3);  // 모니터 상한에서 멈춰요
    go_to(menu, Row::Shake);
    for (int i = 0; i < 3; ++i) (void)menu.handle(SettingsInput::Left);
    EXPECT_EQ(menu.draft().shake_percent, 70);
    for (int i = 0; i < 20; ++i) (void)menu.handle(SettingsInput::Left);
    EXPECT_EQ(menu.draft().shake_percent, 0);
    go_to(menu, Row::FrameLimit);
    (void)menu.handle(SettingsInput::Left);  // 제한 없음 → 144
    EXPECT_EQ(menu.draft().frame_limit, 144);
    EXPECT_TRUE(menu.changed());
    EXPECT_EQ(menu.applied(), GameSettings{});  // 적용 전에는 그대로
}

TEST(SettingsMenu, FullscreenDisablesTheScaleRow) {
    SettingsMenu menu(GameSettings{}, 3);
    EXPECT_TRUE(menu.enabled(Row::WindowScale));
    (void)menu.handle(SettingsInput::Confirm);  // 창 모드 줄에서 Enter = 바꾸기
    EXPECT_EQ(menu.draft().window_mode, WindowMode::Fullscreen);
    EXPECT_FALSE(menu.enabled(Row::WindowScale));
    (void)menu.handle(SettingsInput::Down);  // 흐린 배율은 건너뛰어요
    EXPECT_EQ(menu.current(), Row::VSync);
}

TEST(SettingsMenu, ApplyMakesTheDraftCurrentAndStaysOpen) {
    SettingsMenu menu(GameSettings{}, 3);
    go_to(menu, Row::VSync);
    (void)menu.handle(SettingsInput::Right);
    go_to(menu, Row::Apply);
    EXPECT_EQ(menu.handle(SettingsInput::Confirm), Result::Apply);
    EXPECT_FALSE(menu.applied().vsync);
    EXPECT_FALSE(menu.changed());
    EXPECT_EQ(menu.applied_count(), 1);
    EXPECT_EQ(menu.handle(SettingsInput::Back), Result::Close);  // 바꾼 것이 없으면 바로 닫혀요
}

TEST(SettingsMenu, LeavingWithChangesAsksFirst) {
    SettingsMenu menu(GameSettings{}, 3);
    go_to(menu, Row::Flash);
    (void)menu.handle(SettingsInput::Left);
    EXPECT_EQ(menu.handle(SettingsInput::Back), Result::None);
    EXPECT_EQ(menu.page(), Page::ConfirmDiscard);
    EXPECT_EQ(menu.handle(SettingsInput::Back), Result::None);  // 돌아가서 마저 고치기
    EXPECT_EQ(menu.page(), Page::Main);
    EXPECT_EQ(menu.draft().flash_percent, 90);
    go_to(menu, Row::Cancel);
    (void)menu.handle(SettingsInput::Confirm);  // 취소도 같은 확인
    EXPECT_EQ(menu.page(), Page::ConfirmDiscard);
    EXPECT_EQ(menu.handle(SettingsInput::Confirm), Result::Close);  // 버리기
    EXPECT_FALSE(menu.changed());
}

TEST(SettingsMenu, DefaultsResetsTheDraftOnly) {
    GameSettings custom;
    custom.music_volume = 10;
    custom.window_scale = 4;
    SettingsMenu menu(custom, 3);  // 이 모니터에는 ×3까지
    EXPECT_EQ(menu.applied().window_scale, 3);
    go_to(menu, Row::Defaults);
    (void)menu.handle(SettingsInput::Confirm);
    EXPECT_EQ(menu.draft().music_volume, GameSettings{}.music_volume);
    EXPECT_EQ(menu.applied().music_volume, 10);
}

TEST(SettingsMenu, KeysPageRebindsTheDraft) {
    SettingsMenu menu(GameSettings{}, 3);
    go_to(menu, Row::Keys);
    (void)menu.handle(SettingsInput::Confirm);
    ASSERT_EQ(menu.page(), Page::Keys);
    (void)menu.handle(SettingsInput::Right);  // 위로 가기 둘째 칸 (W)
    (void)menu.handle(SettingsInput::Confirm);
    EXPECT_TRUE(menu.waiting_for_key());
    EXPECT_EQ(menu.handle(SettingsInput::Back), Result::None);  // 기다리는 중에는 handle이 아니라 capture
    EXPECT_TRUE(menu.waiting_for_key());
    menu.capture(Key::P);
    EXPECT_FALSE(menu.waiting_for_key());
    EXPECT_EQ(menu.draft().keys.key(0, 1), Key::P);
    EXPECT_EQ(menu.applied().keys.key(0, 1), Key::W);  // 적용 전
    (void)menu.handle(SettingsInput::Back);
    EXPECT_EQ(menu.page(), Page::Main);
    EXPECT_TRUE(menu.changed());
}

}  // namespace
