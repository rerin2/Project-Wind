#pragma once

// 이 파일은 무엇을 하나요?
// 상점 하나의 설명이에요. (명세 11.3, 18b) content/shops/*.json에서 읽어요.
// - 파는 물건 목록: 아이템(물약·무기) 또는 마술. 개수는 떨어지지 않아요. 마술은 한 번 배우면 다시 살 수 없어요.
// - 아이템 값은 아이템 도감의 price예요 (살 때와 되팔 때가 같은 값을 봐요). 마술 값은 여기에 적어요.
// - 되팔기는 도감 값의 sell_percent%예요. 100을 넘을 수 없어서, 사고팔기를 되풀이해도 룬이 늘지 않아요.
// 순수한 값만 담아서 그림·SDL과 상관없어요.

#include <cstdint>
#include <string>
#include <vector>

namespace wind::shop {

enum class StockKind : std::uint8_t { Item, Spell };

// 진열된 상품 하나
struct StockEntry {
    StockKind kind = StockKind::Item;
    std::string id;          // 아이템 id 또는 마술 id
    std::int64_t price = 0;  // 마술 값 (룬). 아이템이면 0이고 도감의 price를 써요
};

struct ShopData {
    std::string id;
    std::string title;              // 창 위에 보여 줄 이름 ("모카네 가판대")
    std::int32_t sell_percent = 0;  // 되팔 때 받는 비율 (0~100, 0이면 사 주지 않아요)
    std::vector<StockEntry> stock;  // 진열 순서대로
};

}  // namespace wind::shop
