#pragma once

// 이 파일은 무엇을 하나요?
// 상점 거래 규칙이에요. (명세 11.3, 18b)
// 거래는 "전부 성공 또는 전부 실패"예요: 값·룬·가방 자리를 먼저 모두 확인하고, 다 괜찮을 때만 룬과 물건을 함께 바꿔요.
// Done이 아니면 지갑도 가방도 마술 공책도 하나도 안 바뀌어요.
// 게임 규칙이라 SDL을 몰라요.

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace wind::items {
class Inventory;
class ItemCatalog;
struct ItemDef;
}  // namespace wind::items
namespace wind::progression {
class RuneWallet;
class SpellBook;
}  // namespace wind::progression

namespace wind::shop {

inline constexpr std::int32_t kMaxTradeCount = 99;  // 한 번에 사고팔 수 있는 개수

enum class TradeResult : std::uint8_t {
    Done,
    NotForSale,      // 모르는 물건, 값이 없는 물건, 빈 칸, 이상한 개수
    NotEnoughRunes,  // 룬이 모자라요
    BagFull,         // 가방에 다 들어가지 않아요
    WalletFull,      // 받으면 룬 상한을 넘어요 (넘친 룬을 버리지 않게 거래를 안 해요)
    AlreadyKnown,    // 이미 배운 마술
};

// 이 아이템 하나를 되팔면 받는 룬 = 도감 값 × 비율 (소수점 버림). 비율은 0~100으로 잘라요
[[nodiscard]] std::int64_t sell_price(const items::ItemDef& item, std::int32_t sell_percent);
// 지금 룬과 가방 자리로 한 번에 몇 개까지 살 수 있나요? (0 ~ kMaxTradeCount)
[[nodiscard]] std::int32_t max_buy_count(const progression::RuneWallet& wallet, const items::Inventory& bag,
                                         const items::ItemCatalog& catalog, std::string_view item_id);

// 아이템 count개를 도감 값으로 사요
TradeResult buy_item(progression::RuneWallet& wallet, items::Inventory& bag, const items::ItemCatalog& catalog,
                     std::string_view item_id, std::int32_t count);
// 가방의 slot 칸에서 count개를 팔아요
TradeResult sell_item(progression::RuneWallet& wallet, items::Inventory& bag, const items::ItemCatalog& catalog,
                      std::size_t slot, std::int32_t count, std::int32_t sell_percent);
// 마술을 사서 배워요 (마술 칸에 넣는 일은 게임 쪽이 이어서 해요)
TradeResult buy_spell(progression::RuneWallet& wallet, progression::SpellBook& book, std::string_view spell_id,
                      std::int64_t price);

}  // namespace wind::shop
