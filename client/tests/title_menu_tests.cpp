// 이 파일은 무엇을 하나요?
// 타이틀 첫 메뉴 규칙(17a)을 숙제 검사(테스트)해요: 이어하기 켜기/끄기, 흐린 설정 건너뛰기, 처음 커서.
#include "game/ui/title_menu.hpp"

#include <gtest/gtest.h>

namespace {

using wind::game::MenuInput;
using wind::game::TitleMenu;
using Item = TitleMenu::Item;

TEST(TitleMenu, WithoutSavesContinueIsOffAndNewGameIsFirst) {
    TitleMenu menu(false);
    EXPECT_FALSE(menu.enabled(Item::Continue));
    EXPECT_TRUE(menu.enabled(Item::Settings));  // 설정은 17b부터 켜져요
    EXPECT_EQ(menu.current(), Item::NewGame);
    (void)menu.handle(MenuInput::Down);  // 이어하기는 흐려서 건너뛰어요
    EXPECT_EQ(menu.current(), Item::Settings);
    (void)menu.handle(MenuInput::Down);
    EXPECT_EQ(menu.current(), Item::Quit);
    (void)menu.handle(MenuInput::Down);  // 끝에서 처음으로
    EXPECT_EQ(menu.current(), Item::NewGame);
}

TEST(TitleMenu, WithASaveContinueIsFirst) {
    TitleMenu menu(true);
    EXPECT_EQ(menu.current(), Item::Continue);
    EXPECT_EQ(menu.handle(MenuInput::Confirm), Item::Continue);
    (void)menu.handle(MenuInput::Up);
    EXPECT_EQ(menu.handle(MenuInput::Confirm), Item::NewGame);
}

TEST(TitleMenu, BackAndSidewaysDoNothing) {
    TitleMenu menu(true);
    EXPECT_FALSE(menu.handle(MenuInput::Back).has_value());
    EXPECT_FALSE(menu.handle(MenuInput::Left).has_value());
    EXPECT_EQ(menu.current(), Item::Continue);
}

}  // namespace
