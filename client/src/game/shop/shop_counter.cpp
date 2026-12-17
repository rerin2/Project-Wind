// 이 파일은 무엇을 하나요?
// 상점 계산대: 상품 확인, 화면 줄 만들기, 거래 넘기기.

#include "game/shop/shop_counter.hpp"

#include "game/combat/spell_shelf.hpp"
#include "game/progression/hero_progress.hpp"

#include "wind/items/inventory.hpp"
#include "wind/items/item_catalog.hpp"
#include "wind/log.hpp"

#include <algorithm>
#include <utility>

namespace wind::game {

ShopCounter::ShopCounter(shop::ShopData data, const std::filesystem::path& content_root, items::Inventory& bag,
                         const items::ItemCatalog& catalog, SpellShelf& spells, HeroProgress& progress)
    : data_(std::move(data)), bag_(bag), catalog_(catalog), spells_(spells), progress_(progress) {
    // 진짜 있는 상품만 남겨요. 마술은 이름과 아이콘을 보여 주려고 미리 선반에 올려요 (배우는 것은 아니에요)
    std::erase_if(data_.stock, [&](const shop::StockEntry& entry) {
        if (entry.kind == shop::StockKind::Spell) return !spells_.load(content_root, entry.id);  // 이유는 선반이 기록해요
        const auto* item = catalog_.find(entry.id);
        if (item != nullptr && item->price > 0) return false;
        log::warn("Shop '{}': item '{}' is unknown or has no price", data_.id, entry.id);
        return true;
    });
}

std::vector<ShopRow> ShopCounter::rows(ShopTab tab) const {
    return tab == ShopTab::Buy ? buy_rows() : sell_rows();
}

std::vector<ShopRow> ShopCounter::buy_rows() const {
    std::vector<ShopRow> rows;
    for (std::size_t i = 0; i < data_.stock.size(); ++i) {
        const auto& entry = data_.stock[i];
        ShopRow row{.kind = entry.kind, .id = entry.id, .source = i};
        if (entry.kind == shop::StockKind::Spell) {
            const auto& spell = *spells_.find(entry.id);  // 만들 때 선반에 올렸어요
            row.name = spell.name;
            row.icon = spell.icon;
            row.price = entry.price;
            row.learned = progress_.spells().knows(entry.id);
            row.max_count = !row.learned && progress_.runes() >= entry.price ? 1 : 0;
        } else {
            const auto& item = *catalog_.find(entry.id);  // 만들 때 확인했어요
            row.name = item.name;
            row.icon = item.icon;
            row.rarity = item.rarity;
            row.price = item.price;
            row.owned = bag_.count_of(entry.id);
            row.max_count = shop::max_buy_count(progress_.wallet(), bag_, catalog_, entry.id);
        }
        rows.push_back(std::move(row));
    }
    return rows;
}

std::vector<ShopRow> ShopCounter::sell_rows() const {
    std::vector<ShopRow> rows;
    const std::int64_t room = progression::RuneWallet::kMax - progress_.runes();  // 지갑에 더 들어가는 룬
    for (std::size_t slot = 0; slot < bag_.slot_count(); ++slot) {
        const auto& stack = bag_.at(slot);
        const auto* item = stack ? catalog_.find(stack->item_id) : nullptr;
        const std::int64_t price = item != nullptr ? shop::sell_price(*item, data_.sell_percent) : 0;
        if (price <= 0) continue;  // 사 주지 않는 물건
        const std::int64_t most = std::min<std::int64_t>({stack->count, shop::kMaxTradeCount, room / price});
        rows.push_back({.id = item->id,
                        .name = item->name,
                        .icon = item->icon,
                        .rarity = item->rarity,
                        .price = price,
                        .owned = stack->count,
                        .max_count = static_cast<std::int32_t>(most),
                        .source = slot});
    }
    return rows;
}

shop::TradeResult ShopCounter::trade(ShopTab tab, const ShopRow& row, std::int32_t count) {
    auto& wallet = progress_.wallet();
    if (tab == ShopTab::Sell) {
        // 그사이 칸의 물건이 달라졌으면 팔지 않아요
        const auto& stack = bag_.at(row.source);
        if (!stack || stack->item_id != row.id) return shop::TradeResult::NotForSale;
        return shop::sell_item(wallet, bag_, catalog_, row.source, count, data_.sell_percent);
    }
    if (row.source >= data_.stock.size() || data_.stock[row.source].id != row.id) return shop::TradeResult::NotForSale;
    const auto& entry = data_.stock[row.source];
    if (entry.kind == shop::StockKind::Item) return shop::buy_item(wallet, bag_, catalog_, entry.id, count);
    const auto result = shop::buy_spell(wallet, progress_.spells(), entry.id, entry.price);
    if (result == shop::TradeResult::Done) {
        (void)progress_.slot_new_spell(entry.id, spells_.find(entry.id)->intelligence_required);
    }
    return result;
}

}  // namespace wind::game
