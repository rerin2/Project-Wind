// 이 파일은 무엇을 하나요?
// 사기·팔기·마술 사기. 모두 "먼저 전부 확인 → 그다음 한꺼번에 바꾸기" 순서예요.

#include "wind/shop/trade.hpp"

#include "wind/items/inventory.hpp"
#include "wind/items/item_catalog.hpp"
#include "wind/progression/rune_wallet.hpp"
#include "wind/progression/spell_book.hpp"

#include <algorithm>
#include <string>

namespace wind::shop {
namespace {

bool good_count(std::int32_t count) {
    return count >= 1 && count <= kMaxTradeCount;
}

}  // namespace

std::int64_t sell_price(const items::ItemDef& item, std::int32_t sell_percent) {
    return item.price * std::clamp(sell_percent, 0, 100) / 100;
}

std::int32_t max_buy_count(const progression::RuneWallet& wallet, const items::Inventory& bag,
                           const items::ItemCatalog& catalog, std::string_view item_id) {
    const auto* item = catalog.find(item_id);
    if (item == nullptr || item->price <= 0) return 0;
    // 룬으로 살 수 있는 만큼에서 시작해, 가방에 다 들어갈 때까지 하나씩 줄여요
    auto count = static_cast<std::int32_t>(std::min<std::int64_t>(wallet.amount() / item->price, kMaxTradeCount));
    while (count > 0 && !bag.can_add(catalog, item_id, count)) --count;
    return count;
}

TradeResult buy_item(progression::RuneWallet& wallet, items::Inventory& bag, const items::ItemCatalog& catalog,
                     std::string_view item_id, std::int32_t count) {
    // 1) 확인: 파는 물건인지 → 룬 → 가방 자리
    const auto* item = catalog.find(item_id);
    if (item == nullptr || item->price <= 0 || !good_count(count)) return TradeResult::NotForSale;
    const std::int64_t total = item->price * count;  // 값과 개수 모두 상한이 있어서 넘치지 않아요
    if (wallet.amount() < total) return TradeResult::NotEnoughRunes;
    // 2) 바꾸기: 가방에 못 넣으면 여기서 끝나고, 룬은 위에서 확인해서 꼭 내져요
    if (!bag.try_add(catalog, item_id, count)) return TradeResult::BagFull;
    (void)wallet.try_spend(total);
    return TradeResult::Done;
}

TradeResult sell_item(progression::RuneWallet& wallet, items::Inventory& bag, const items::ItemCatalog& catalog,
                      std::size_t slot, std::int32_t count, std::int32_t sell_percent) {
    // 1) 확인: 칸에 그만큼 있는지, 사 주는 물건인지, 받을 룬이 지갑에 다 들어가는지
    const auto& stack = bag.at(slot);
    const auto* item = stack ? catalog.find(stack->item_id) : nullptr;
    const std::int64_t each = item != nullptr ? sell_price(*item, sell_percent) : 0;
    if (each <= 0 || !good_count(count) || count > stack->count) return TradeResult::NotForSale;
    const std::int64_t total = each * count;
    if (total > progression::RuneWallet::kMax - wallet.amount()) return TradeResult::WalletFull;
    // 2) 바꾸기
    if (!bag.take_at(slot, count)) return TradeResult::NotForSale;
    (void)wallet.add(total);
    return TradeResult::Done;
}

TradeResult buy_spell(progression::RuneWallet& wallet, progression::SpellBook& book, std::string_view spell_id,
                      std::int64_t price) {
    if (spell_id.empty() || price <= 0) return TradeResult::NotForSale;
    if (book.knows(spell_id)) return TradeResult::AlreadyKnown;
    if (wallet.amount() < price) return TradeResult::NotEnoughRunes;
    if (!book.learn(std::string(spell_id))) return TradeResult::AlreadyKnown;
    (void)wallet.try_spend(price);
    return TradeResult::Done;
}

}  // namespace wind::shop
