// 이 파일은 무엇을 하나요?
// 상점 창의 생각(ShopScreen, 18b)을 숙제 검사해요: 커서·스크롤·탭, 개수 고르기, 거래 못 하는 줄, 줄이 줄었을 때.
#include "game/ui/shop_screen.hpp"

#include <gtest/gtest.h>

using wind::game::ShopInput;
using wind::game::ShopResult;
using wind::game::ShopScreen;
using wind::game::ShopTab;

namespace {

ShopScreen opened() {
    ShopScreen s;
    s.open();
    return s;
}

}  // namespace

TEST(ShopScreen, CursorWrapsAndScrolls) {
    auto s = opened();
    EXPECT_EQ(s.handle(ShopInput::Up, 12, 1), ShopResult::Moved);  // 첫 줄에서 위 = 마지막 줄
    EXPECT_EQ(s.row(), 11u);
    EXPECT_EQ(s.top(), 12u - ShopScreen::kVisibleRows);
    s.handle(ShopInput::Down, 12, 1);
    EXPECT_EQ(s.row(), 0u);
    EXPECT_EQ(s.top(), 0u);
    EXPECT_EQ(s.handle(ShopInput::Down, 1, 1), ShopResult::None);  // 한 줄뿐이면 안 움직여요
}

TEST(ShopScreen, TabsRememberTheirPlace) {
    auto s = opened();
    s.handle(ShopInput::Down, 5, 1);
    EXPECT_EQ(s.handle(ShopInput::NextTab, 5, 1), ShopResult::Moved);
    EXPECT_EQ(s.tab(), ShopTab::Sell);
    EXPECT_EQ(s.row(), 0u);
    s.handle(ShopInput::Left, 3, 1);
    EXPECT_EQ(s.tab(), ShopTab::Buy);
    EXPECT_EQ(s.row(), 1u);
}

TEST(ShopScreen, CountIsChosenBeforeTrading) {
    auto s = opened();
    EXPECT_EQ(s.handle(ShopInput::Confirm, 5, 23), ShopResult::Picked);
    EXPECT_TRUE(s.counting());
    EXPECT_EQ(s.count(), 1);
    s.handle(ShopInput::Left, 5, 23);  // 1에서 왼쪽 = 가장 많이
    EXPECT_EQ(s.count(), 23);
    s.handle(ShopInput::Right, 5, 23);
    s.handle(ShopInput::Up, 5, 23);
    EXPECT_EQ(s.count(), 11);
    s.handle(ShopInput::Up, 5, 23);
    s.handle(ShopInput::Up, 5, 23);
    EXPECT_EQ(s.count(), 23);  // 되는 만큼까지만
    EXPECT_EQ(s.handle(ShopInput::Confirm, 5, 23), ShopResult::Trade);
    EXPECT_FALSE(s.counting());
    EXPECT_EQ(s.count(), 23);
}

TEST(ShopScreen, BackClosesOneStepAtATime) {
    auto s = opened();
    s.handle(ShopInput::Confirm, 5, 2);
    EXPECT_EQ(s.handle(ShopInput::Back, 5, 2), ShopResult::Back);
    EXPECT_TRUE(s.is_open());
    EXPECT_EQ(s.handle(ShopInput::Back, 5, 2), ShopResult::Closed);
    EXPECT_FALSE(s.is_open());
    EXPECT_EQ(s.handle(ShopInput::Confirm, 5, 2), ShopResult::None);  // 닫힌 뒤에는 아무 일도 없어요
}

TEST(ShopScreen, UntradableRowIsDenied) {
    auto s = opened();
    EXPECT_EQ(s.handle(ShopInput::Confirm, 5, 0), ShopResult::Denied);
    EXPECT_FALSE(s.counting());
    EXPECT_EQ(s.handle(ShopInput::Confirm, 0, 0), ShopResult::None);  // 빈 목록
}

TEST(ShopScreen, SettleKeepsTheCursorInsideAShorterList) {
    auto s = opened();
    s.handle(ShopInput::Up, 12, 1);
    s.settle(9);
    EXPECT_EQ(s.row(), 8u);
    EXPECT_EQ(s.top(), 1u);
    s.settle(0);
    EXPECT_EQ(s.row(), 0u);
    EXPECT_EQ(s.top(), 0u);
}
