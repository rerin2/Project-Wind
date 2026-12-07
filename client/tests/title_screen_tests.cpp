// 이 파일은 무엇을 하나요?
// 타이틀 화면 흐름(17a)을 숙제 검사(테스트)해요:
// 로고 → 메뉴(시간이 지나거나 키), 새 게임 → 슬롯 → 이름 → 끝, 이어하기 → 슬롯 → 끝, 뒤로 가기, 게임 끄기.
#include "game/ui/title_screen.hpp"

#include <gtest/gtest.h>

namespace {

using wind::game::SlotSummary;
using wind::game::TitleChoice;
using wind::game::TitleInput;
using wind::game::TitleScreen;
using Page = TitleScreen::Page;
using State = SlotSummary::State;

constexpr float kFrame = 1.0f / 60.0f;

std::array<SlotSummary, 3> one_save() {
    return {SlotSummary{1, State::Ready, "나비", 2, "maps/test_meadow.json", 10.0, 100},
            SlotSummary{2, State::Empty, "", 0, "", 0.0, 0}, SlotSummary{3, State::Empty, "", 0, "", 0.0, 0}};
}

TitleInput press_up() { TitleInput i; i.up = true; return i; }
TitleInput press_down() { TitleInput i; i.down = true; return i; }
TitleInput press_confirm() { TitleInput i; i.confirm = true; return i; }
TitleInput press_back() { TitleInput i; i.back = true; return i; }

// 로고를 건너뛰고 메뉴에 선 화면
TitleScreen at_menu(const std::array<SlotSummary, 3>& slots) {
    TitleScreen title(slots);
    (void)title.update(kFrame, press_confirm());  // 아무 키나 누르면 로고 건너뛰기 (그 키는 메뉴로 안 가요)
    return title;
}

TEST(TitleScreen, LogoTurnsIntoMenuByTimeOrKey) {
    TitleScreen waiting(one_save());
    EXPECT_EQ(waiting.page(), Page::Logo);
    EXPECT_FLOAT_EQ(waiting.menu_progress(), 0.0f);
    (void)waiting.update(TitleScreen::kLogoSeconds + 0.01f, {});
    EXPECT_EQ(waiting.page(), Page::Menu);
    EXPECT_FLOAT_EQ(waiting.logo_progress(), 1.0f);

    const auto skipped = at_menu(one_save());
    EXPECT_EQ(skipped.page(), Page::Menu);
    EXPECT_EQ(skipped.menu().current(), wind::game::TitleMenu::Item::Continue);  // 키가 메뉴를 고르지 않았어요
}

TEST(TitleScreen, NewGameGoesThroughSlotsAndName) {
    auto title = at_menu(one_save());
    (void)title.update(kFrame, press_up());       // 새 게임
    (void)title.update(kFrame, press_confirm());
    EXPECT_EQ(title.page(), Page::Slots);
    EXPECT_FALSE(title.wants_text());
    (void)title.update(kFrame, press_confirm());  // 첫 빈 슬롯 2
    EXPECT_EQ(title.page(), Page::Name);
    EXPECT_TRUE(title.wants_text());
    TitleInput typed;
    typed.typed = "바람";
    (void)title.update(kFrame, typed);
    const auto choice = title.update(kFrame, press_confirm());
    ASSERT_TRUE(choice.has_value());
    EXPECT_EQ(choice->kind, TitleChoice::Kind::NewGame);
    EXPECT_EQ(choice->slot, 2);
    EXPECT_EQ(choice->hero_name, "바람");
    EXPECT_FALSE(title.update(kFrame, press_confirm()).has_value());  // 끝난 뒤에는 조용히
}

TEST(TitleScreen, ContinuePicksTheSavedSlot) {
    auto title = at_menu(one_save());
    (void)title.update(kFrame, press_confirm());  // 이어하기
    const auto choice = title.update(kFrame, press_confirm());  // 가장 최근 슬롯 1
    ASSERT_TRUE(choice.has_value());
    EXPECT_EQ(choice->kind, TitleChoice::Kind::Continue);
    EXPECT_EQ(choice->slot, 1);
}

TEST(TitleScreen, BackWalksUpTheScreens) {
    auto title = at_menu(one_save());
    (void)title.update(kFrame, press_up());
    (void)title.update(kFrame, press_confirm());   // 새 게임 → 슬롯
    (void)title.update(kFrame, press_confirm());   // 슬롯 2 → 이름
    (void)title.update(kFrame, press_back());      // 이름 → 슬롯
    EXPECT_EQ(title.page(), Page::Slots);
    (void)title.update(kFrame, press_back());      // 슬롯 → 메뉴
    EXPECT_EQ(title.page(), Page::Menu);
    EXPECT_FALSE(title.picker().has_value());
}

TEST(TitleScreen, QuitFromTheMenu) {
    auto title = at_menu(one_save());
    (void)title.update(kFrame, press_down());  // 이어하기 → 설정 → 게임 끄기
    (void)title.update(kFrame, press_down());
    const auto choice = title.update(kFrame, press_confirm());
    ASSERT_TRUE(choice.has_value());
    EXPECT_EQ(choice->kind, TitleChoice::Kind::Quit);
}

// 설정 (17b): 고르면 요청만 남기고 타이틀은 메뉴에 그대로 (한 번 읽으면 지워져요)
TEST(TitleScreen, SettingsIsARequestNotAnEnding) {
    auto title = at_menu(one_save());
    (void)title.update(kFrame, press_down());  // 이어하기 → 설정
    EXPECT_FALSE(title.update(kFrame, press_confirm()).has_value());
    EXPECT_EQ(title.page(), Page::Menu);
    EXPECT_TRUE(title.take_settings_request());
    EXPECT_FALSE(title.take_settings_request());
}

TEST(TitleScreen, LettersDoNotMoveTheMenuWhileNaming) {
    // 이름 화면은 typed 글자만 받아요 (W·S 같은 글자가 위·아래로 쓰이면 안 돼요)
    auto title = at_menu(one_save());
    (void)title.update(kFrame, press_up());
    (void)title.update(kFrame, press_confirm());
    (void)title.update(kFrame, press_confirm());
    TitleInput typed;
    typed.typed = "ws";
    typed.down = true;  // 혹시 같이 와도 이름 화면은 위·아래를 쓰지 않아요
    (void)title.update(kFrame, typed);
    EXPECT_EQ(title.page(), Page::Name);
    EXPECT_EQ(title.name_entry().text(), "ws");
}

}  // namespace
