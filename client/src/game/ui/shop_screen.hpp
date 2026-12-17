#pragma once

// 이 파일은 무엇을 하나요?
// 상점 창의 "생각" 부분이에요. (명세 11.3, 18b) 그리기는 app의 ShopView, 거래는 ShopCounter가 해요.
// - 목록: 위·아래로 물건 고르기(끝에서 반대쪽으로), 왼쪽·오른쪽 또는 Tab으로 사기 ↔ 팔기
// - 확인을 누르면 개수 고르기: 왼쪽·오른쪽 = 1개씩(끝에서 반대쪽으로), 위·아래 = 10개씩.
//   한 번 더 확인하면 거래. 늘 개수 창을 거쳐서, 비싼 물건을 실수로 사지 않아요.
// - 뒤로: 개수 창이면 목록으로, 목록이면 상점 닫기
// 줄 수와 "몇 개까지 되는지"는 부르는 쪽이 알려 줘요. SDL을 몰라서 창 없이 테스트할 수 있어요.

#include "game/shop/shop_counter.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace wind::game {

enum class ShopInput : std::uint8_t { Up, Down, Left, Right, Confirm, Back, NextTab };
// 키 하나의 결과 (앱이 보고 소리를 내거나 거래를 해요)
enum class ShopResult : std::uint8_t {
    None,
    Moved,    // 커서·탭·개수가 바뀌었어요
    Picked,   // 개수 창이 열렸어요
    Back,     // 개수 창이 닫혔어요
    Closed,   // 상점이 닫혔어요
    Trade,    // 고른 줄을 count()개 거래해 주세요
    Denied,   // 지금은 거래할 수 없는 줄이에요 (룬 모자람, 가방 가득 등)
};

class ShopScreen {
public:
    static constexpr std::size_t kVisibleRows = 8;  // 한 번에 보이는 줄 수

    void open();  // 사기 탭, 첫 줄부터
    [[nodiscard]] bool is_open() const { return open_; }

    // rows: 지금 탭의 줄 수, max_count: 고른 줄을 한 번에 거래할 수 있는 개수
    ShopResult handle(ShopInput input, std::size_t rows, std::int32_t max_count);
    // 거래 뒤 줄 수가 줄었을 때 커서와 스크롤을 목록 안으로 맞춰요
    void settle(std::size_t rows);

    [[nodiscard]] ShopTab tab() const { return tab_; }
    [[nodiscard]] std::size_t row() const { return places_[static_cast<std::size_t>(tab_)].row; }
    // 맨 위에 보이는 줄 번호 (스크롤)
    [[nodiscard]] std::size_t top() const { return places_[static_cast<std::size_t>(tab_)].top; }
    [[nodiscard]] bool counting() const { return counting_; }
    [[nodiscard]] std::int32_t count() const { return count_; }

private:
    // 탭마다 기억하는 자리
    struct Place {
        std::size_t row = 0;
        std::size_t top = 0;
    };
    ShopResult handle_count(ShopInput input, std::int32_t max_count);

    bool open_ = false;
    bool counting_ = false;
    ShopTab tab_ = ShopTab::Buy;
    std::int32_t count_ = 1;
    std::array<Place, kShopTabCount> places_{};
};

}  // namespace wind::game
