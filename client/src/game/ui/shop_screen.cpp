// 이 파일은 무엇을 하나요?
// 상점 창의 커서·탭·개수 움직이기.

#include "game/ui/shop_screen.hpp"

#include <algorithm>

namespace wind::game {
namespace {

constexpr std::int32_t kBigStep = 10;  // 위·아래 한 번에 바뀌는 개수

}  // namespace

void ShopScreen::open() {
    *this = {};
    open_ = true;
}

void ShopScreen::settle(std::size_t rows) {
    auto& place = places_[static_cast<std::size_t>(tab_)];
    place.row = rows == 0 ? 0 : std::min(place.row, rows - 1);
    // 고른 줄이 보이게 스크롤하고, 목록이 짧아졌으면 아래 빈 자리가 남지 않게 올려요
    if (place.row < place.top) place.top = place.row;
    if (place.row >= place.top + kVisibleRows) place.top = place.row + 1 - kVisibleRows;
    place.top = rows > kVisibleRows ? std::min(place.top, rows - kVisibleRows) : 0;
}

ShopResult ShopScreen::handle(ShopInput input, std::size_t rows, std::int32_t max_count) {
    if (!open_) return ShopResult::None;
    if (counting_) return handle_count(input, max_count);
    auto& place = places_[static_cast<std::size_t>(tab_)];
    switch (input) {
        case ShopInput::Up:
        case ShopInput::Down:
            if (rows < 2) return ShopResult::None;
            place.row = (place.row + (input == ShopInput::Down ? 1 : rows - 1)) % rows;  // 끝에서 반대쪽으로
            settle(rows);
            return ShopResult::Moved;
        case ShopInput::Left:
        case ShopInput::Right:
        case ShopInput::NextTab:  // 탭이 둘뿐이라 어느 쪽이든 다른 탭이에요
            tab_ = tab_ == ShopTab::Buy ? ShopTab::Sell : ShopTab::Buy;
            return ShopResult::Moved;
        case ShopInput::Confirm:
            if (rows == 0) return ShopResult::None;
            if (max_count < 1) return ShopResult::Denied;
            counting_ = true;
            count_ = 1;
            return ShopResult::Picked;
        case ShopInput::Back:
            open_ = false;
            return ShopResult::Closed;
    }
    return ShopResult::None;
}

ShopResult ShopScreen::handle_count(ShopInput input, std::int32_t max_count) {
    const std::int32_t most = std::max(max_count, 1);
    const std::int32_t before = count_;
    switch (input) {
        case ShopInput::Left: count_ = count_ <= 1 ? most : count_ - 1; break;
        case ShopInput::Right: count_ = count_ >= most ? 1 : count_ + 1; break;
        case ShopInput::Up: count_ = std::min(count_ + kBigStep, most); break;
        case ShopInput::Down: count_ = std::max(count_ - kBigStep, 1); break;
        case ShopInput::NextTab: return ShopResult::None;
        case ShopInput::Back:
            counting_ = false;
            return ShopResult::Back;
        case ShopInput::Confirm:
            counting_ = false;
            return ShopResult::Trade;
    }
    return count_ != before ? ShopResult::Moved : ShopResult::None;
}

}  // namespace wind::game
