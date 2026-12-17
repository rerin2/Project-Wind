#pragma once

// 이 파일은 무엇을 하나요?
// 상점 계산대예요. (명세 11.3, 18b) 상점 파일의 상품 목록을 주인공의 가방·룬·마술 공책과 이어 줘요.
// - rows: 지금 화면에 보여 줄 줄들 (이름, 값, 가진 개수, 한 번에 거래할 수 있는 개수)
//   사기 탭 = 진열된 상품, 팔기 탭 = 가방에서 사 주는 물건이 든 칸
// - trade: 거래하기. 규칙은 shared의 shop/trade가 정해요 (전부 성공 또는 전부 실패)
// - 상점 파일이 모르는 아이템·마술을 가리키면 그 상품만 빼고 이유를 기록해요 (콘텐츠 검사 도구가 미리 잡아요).
// SDL을 몰라서 창 없이 테스트할 수 있어요.

#include "wind/items/item_def.hpp"
#include "wind/shop/shop_data.hpp"
#include "wind/shop/trade.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace wind::items {
class Inventory;
class ItemCatalog;
}  // namespace wind::items

namespace wind::game {

class HeroProgress;
class SpellShelf;

enum class ShopTab : std::uint8_t { Buy, Sell };
inline constexpr std::size_t kShopTabCount = 2;

// 화면의 한 줄
struct ShopRow {
    shop::StockKind kind = shop::StockKind::Item;
    std::string id;
    std::string name;
    int icon = 0;                                   // 아이템 또는 마술 아이콘 판의 칸 번호
    items::Rarity rarity = items::Rarity::Common;   // 이름 색 (마술은 보통색)
    std::int64_t price = 0;                         // 하나의 값 (팔기 탭이면 받을 룬)
    std::int64_t owned = 0;                         // 가진 개수 (팔기 탭이면 그 칸의 개수)
    std::int32_t max_count = 0;                     // 지금 한 번에 거래할 수 있는 개수 (0이면 거래 못 함)
    bool learned = false;                           // 이미 배운 마술
    std::size_t source = 0;                         // 사기 = 상품 번호, 팔기 = 가방 칸 번호
};

class ShopCounter {
public:
    // content_root: 마술 파일을 읽을 콘텐츠 폴더. 나머지는 필드 밖의 물건들이고 이 계산대보다 오래 살아 있어야 해요.
    ShopCounter(shop::ShopData data, const std::filesystem::path& content_root, items::Inventory& bag,
                const items::ItemCatalog& catalog, SpellShelf& spells, HeroProgress& progress);

    [[nodiscard]] const std::string& title() const { return data_.title; }
    [[nodiscard]] std::vector<ShopRow> rows(ShopTab tab) const;
    // 이 줄의 물건을 count개 거래해요. Done이 아니면 아무것도 안 바뀌어요.
    // 마술을 사면 바로 배우고, 지능이 되고 빈 칸이 있으면 마술 칸에도 넣어요.
    shop::TradeResult trade(ShopTab tab, const ShopRow& row, std::int32_t count);

private:
    [[nodiscard]] std::vector<ShopRow> buy_rows() const;
    [[nodiscard]] std::vector<ShopRow> sell_rows() const;

    shop::ShopData data_;
    items::Inventory& bag_;
    const items::ItemCatalog& catalog_;
    SpellShelf& spells_;
    HeroProgress& progress_;
};

}  // namespace wind::game
