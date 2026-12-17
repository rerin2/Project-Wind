// 이 파일은 무엇을 하나요?
// 상점 거래 규칙을 숙제 검사해요. (명세 11.3, 18b)
// 가장 중요한 것: 거래가 실패하면 룬도 가방도 마술도 하나도 안 바뀌어요.
#include "wind/shop/trade.hpp"

#include "wind/items/inventory.hpp"
#include "wind/items/item_catalog.hpp"
#include "wind/progression/rune_wallet.hpp"
#include "wind/progression/spell_book.hpp"

#include <gtest/gtest.h>

namespace {

using namespace wind::shop;
using wind::items::Inventory;
using wind::items::ItemStack;
using wind::progression::RuneWallet;

wind::items::ItemDef item(std::string id, std::int32_t max_stack, std::int64_t price) {
    wind::items::ItemDef def;
    def.id = std::move(id);
    def.max_stack = max_stack;
    def.price = price;
    return def;
}

struct Market {
    Market() {
        catalog.add(item("potion", 20, 40));
        catalog.add(item("sword", 1, 400));
        catalog.add(item("jelly", 99, 3));
        catalog.add(item("key", 1, 0));  // 사고팔 수 없는 물건
    }
    wind::items::ItemCatalog catalog;
    Inventory bag{2};
    RuneWallet wallet{100};
};

TEST(Trade, BuyingMovesRunesAndItemsTogether) {
    Market m;
    EXPECT_EQ(buy_item(m.wallet, m.bag, m.catalog, "potion", 2), TradeResult::Done);
    EXPECT_EQ(m.wallet.amount(), 20);
    EXPECT_EQ(m.bag.count_of("potion"), 2);
}

TEST(Trade, FailedBuyingChangesNothing) {
    Market m;
    EXPECT_EQ(buy_item(m.wallet, m.bag, m.catalog, "potion", 3), TradeResult::NotEnoughRunes);  // 120룬
    EXPECT_EQ(buy_item(m.wallet, m.bag, m.catalog, "key", 1), TradeResult::NotForSale);
    EXPECT_EQ(buy_item(m.wallet, m.bag, m.catalog, "nothing", 1), TradeResult::NotForSale);
    EXPECT_EQ(buy_item(m.wallet, m.bag, m.catalog, "potion", 0), TradeResult::NotForSale);
    EXPECT_EQ(buy_item(m.wallet, m.bag, m.catalog, "potion", -5), TradeResult::NotForSale);
    EXPECT_EQ(buy_item(m.wallet, m.bag, m.catalog, "potion", kMaxTradeCount + 1), TradeResult::NotForSale);
    EXPECT_EQ(m.wallet.amount(), 100);
    EXPECT_EQ(m.bag.free_slots(), 2u);
}

TEST(Trade, FullBagKeepsTheRunes) {
    Market m;
    m.wallet = RuneWallet(100'000);
    EXPECT_EQ(buy_item(m.wallet, m.bag, m.catalog, "sword", 3), TradeResult::BagFull);  // 칸은 둘뿐
    EXPECT_EQ(m.wallet.amount(), 100'000);
    EXPECT_EQ(m.bag.free_slots(), 2u);
}

TEST(Trade, MaxBuyCountLooksAtRunesAndRoom) {
    Market m;
    EXPECT_EQ(max_buy_count(m.wallet, m.bag, m.catalog, "potion"), 2);  // 룬이 먼저 모자라요
    m.wallet = RuneWallet(100'000);
    EXPECT_EQ(max_buy_count(m.wallet, m.bag, m.catalog, "potion"), 40);  // 두 칸 x 20
    EXPECT_EQ(max_buy_count(m.wallet, m.bag, m.catalog, "sword"), 2);
    EXPECT_EQ(max_buy_count(m.wallet, m.bag, m.catalog, "jelly"), kMaxTradeCount);
    EXPECT_EQ(max_buy_count(m.wallet, m.bag, m.catalog, "key"), 0);
    m.wallet = RuneWallet(39);
    EXPECT_EQ(max_buy_count(m.wallet, m.bag, m.catalog, "potion"), 0);
}

TEST(Trade, SellingPaysTheRoundedDownPart) {
    Market m;
    m.bag.place_at(1, ItemStack{"jelly", 10});
    EXPECT_EQ(sell_price(*m.catalog.find("potion"), 75), 30);
    EXPECT_EQ(sell_price(*m.catalog.find("jelly"), 75), 2);    // 2.25 -> 2
    EXPECT_EQ(sell_price(*m.catalog.find("potion"), 500), 40);  // 100%보다 비싸게는 안 사 줘요
    EXPECT_EQ(sell_item(m.wallet, m.bag, m.catalog, 1, 4, 75), TradeResult::Done);
    EXPECT_EQ(m.wallet.amount(), 108);
    EXPECT_EQ(m.bag.at(1)->count, 6);
}

TEST(Trade, FailedSellingChangesNothing) {
    Market m;
    m.bag.place_at(0, ItemStack{"jelly", 3});
    m.bag.place_at(1, ItemStack{"key", 1});
    EXPECT_EQ(sell_item(m.wallet, m.bag, m.catalog, 0, 4, 75), TradeResult::NotForSale);  // 가진 것보다 많이
    EXPECT_EQ(sell_item(m.wallet, m.bag, m.catalog, 0, 0, 75), TradeResult::NotForSale);
    EXPECT_EQ(sell_item(m.wallet, m.bag, m.catalog, 1, 1, 75), TradeResult::NotForSale);  // 값 없는 물건
    EXPECT_EQ(sell_item(m.wallet, m.bag, m.catalog, 9, 1, 75), TradeResult::NotForSale);  // 없는 칸
    EXPECT_EQ(sell_item(m.wallet, m.bag, m.catalog, 0, 1, 0), TradeResult::NotForSale);   // 사 주지 않는 상점
    m.wallet = RuneWallet(RuneWallet::kMax - 1);
    EXPECT_EQ(sell_item(m.wallet, m.bag, m.catalog, 0, 1, 75), TradeResult::WalletFull);  // 넘친 룬을 버리지 않아요
    EXPECT_EQ(m.wallet.amount(), RuneWallet::kMax - 1);
    EXPECT_EQ(m.bag.at(0)->count, 3);
    EXPECT_EQ(m.bag.at(1)->count, 1);
}

TEST(Trade, BuyingAndSellingNeverMakesRunes) {
    Market m;
    ASSERT_EQ(buy_item(m.wallet, m.bag, m.catalog, "potion", 2), TradeResult::Done);
    ASSERT_EQ(sell_item(m.wallet, m.bag, m.catalog, 0, 2, 100), TradeResult::Done);
    EXPECT_EQ(m.wallet.amount(), 100);
}

TEST(Trade, SpellsAreLearnedOnce) {
    Market m;
    wind::progression::SpellBook book;
    EXPECT_EQ(buy_spell(m.wallet, book, "moon_blade", 101), TradeResult::NotEnoughRunes);
    EXPECT_FALSE(book.knows("moon_blade"));
    EXPECT_EQ(buy_spell(m.wallet, book, "moon_blade", 60), TradeResult::Done);
    EXPECT_TRUE(book.knows("moon_blade"));
    EXPECT_EQ(m.wallet.amount(), 40);
    EXPECT_EQ(buy_spell(m.wallet, book, "moon_blade", 10), TradeResult::AlreadyKnown);  // 두 번 내지 않아요
    EXPECT_EQ(buy_spell(m.wallet, book, "", 10), TradeResult::NotForSale);
    EXPECT_EQ(m.wallet.amount(), 40);
}

}  // namespace
