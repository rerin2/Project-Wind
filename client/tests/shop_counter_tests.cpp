// 이 파일은 무엇을 하나요?
// 상점 계산대(ShopCounter, 18b)를 저장소의 진짜 콘텐츠로 숙제 검사해요:
// 개발자와 정한 값, 사고팔기, 마술 배우기, 모르는 상품 빼기, 실패하면 아무것도 안 바뀌기.
#include "game/shop/shop_counter.hpp"

#include "game/combat/spell_shelf.hpp"
#include "game/progression/hero_progress.hpp"

#include "wind/content/item_catalog_loader.hpp"
#include "wind/content/shop_loader.hpp"
#include "wind/items/inventory.hpp"
#include "wind/items/item_catalog.hpp"

#include <gtest/gtest.h>

#include <algorithm>

namespace {

using wind::game::ShopCounter;
using wind::game::ShopRow;
using wind::game::ShopTab;
using wind::shop::TradeResult;

struct Village {
    wind::items::ItemCatalog catalog = *wind::content::load_item_catalog(WIND_TEST_CONTENT_DIR).value;
    wind::items::Inventory bag;
    wind::game::SpellShelf spells;
    wind::game::HeroProgress progress = *wind::game::HeroProgress::load(WIND_TEST_CONTENT_DIR);

    ShopCounter open() { return open(*wind::content::load_shop_file(WIND_TEST_CONTENT_DIR, "shops/moka.json").value); }
    ShopCounter open(wind::shop::ShopData data) {
        return ShopCounter(std::move(data), WIND_TEST_CONTENT_DIR, bag, catalog, spells, progress);
    }
};

ShopRow find(const ShopCounter& counter, ShopTab tab, std::string_view id) {
    const auto rows = counter.rows(tab);
    const auto found = std::ranges::find_if(rows, [&](const ShopRow& row) { return row.id == id; });
    return found != rows.end() ? *found : ShopRow{};
}

TEST(ShopCounter, SellsWhatWasDecided) {
    Village v;
    const auto counter = v.open();
    ASSERT_EQ(counter.rows(ShopTab::Buy).size(), 7u);
    EXPECT_EQ(find(counter, ShopTab::Buy, "hp_potion").price, 40);
    EXPECT_EQ(find(counter, ShopTab::Buy, "dagger").price, 400);
    EXPECT_EQ(find(counter, ShopTab::Buy, "greatsword").price, 1000);
    EXPECT_EQ(find(counter, ShopTab::Buy, "moon_blade").price, 500);
    EXPECT_EQ(find(counter, ShopTab::Buy, "moon_blade").name, "달빛 칼날");
    EXPECT_EQ(find(counter, ShopTab::Buy, "hp_potion").max_count, 0);  // 룬이 없어요
    EXPECT_TRUE(counter.rows(ShopTab::Sell).empty());
}

TEST(ShopCounter, BuysPotionsAndSellsThemForThreeQuarters) {
    Village v;
    v.progress.earn(200);
    auto counter = v.open();
    const auto row = find(counter, ShopTab::Buy, "hp_potion");
    EXPECT_EQ(row.max_count, 5);
    EXPECT_EQ(counter.trade(ShopTab::Buy, row, 3), TradeResult::Done);
    EXPECT_EQ(v.progress.runes(), 80);
    const auto mine = find(counter, ShopTab::Sell, "hp_potion");
    EXPECT_EQ(mine.owned, 3);
    EXPECT_EQ(mine.price, 30);
    EXPECT_EQ(counter.trade(ShopTab::Sell, mine, 3), TradeResult::Done);
    EXPECT_EQ(v.progress.runes(), 170);
    EXPECT_EQ(counter.trade(ShopTab::Sell, mine, 1), TradeResult::NotForSale);  // 이미 빈 칸
    EXPECT_EQ(v.progress.runes(), 170);
}

TEST(ShopCounter, StartingSwordDoesNotPayForANewWeapon) {
    Village v;
    v.bag.try_add(v.catalog, "longsword", 1);
    const auto counter = v.open();
    const auto sword = find(counter, ShopTab::Sell, "longsword").price;
    EXPECT_EQ(sword, 150);
    EXPECT_LT(sword, find(counter, ShopTab::Buy, "dagger").price);
}

TEST(ShopCounter, SpellIsLearnedAndSlottedWhenIntelligenceAllows) {
    Village v;
    v.progress.earn(2000);
    auto counter = v.open();
    // 지능 10: 배우기만 하고 마술 칸에는 안 들어가요 (요구 14)
    EXPECT_EQ(counter.trade(ShopTab::Buy, find(counter, ShopTab::Buy, "moon_blade"), 1), TradeResult::Done);
    EXPECT_TRUE(v.progress.spells().knows("moon_blade"));
    EXPECT_EQ(v.progress.spells().in_slot(0, 4), "");
    const auto again = find(counter, ShopTab::Buy, "moon_blade");
    EXPECT_TRUE(again.learned);
    EXPECT_EQ(again.max_count, 0);
    EXPECT_EQ(counter.trade(ShopTab::Buy, again, 1), TradeResult::AlreadyKnown);
    EXPECT_EQ(v.progress.runes(), 1500);

    wind::progression::Stats smart;
    smart[wind::progression::StatId::Intelligence] = 20;
    Village wise;
    ASSERT_TRUE(wise.progress.restore(smart, 1000, std::nullopt, std::nullopt, {}));
    auto wise_counter = wise.open();
    EXPECT_EQ(wise_counter.trade(ShopTab::Buy, find(wise_counter, ShopTab::Buy, "star_swarm"), 1), TradeResult::Done);
    EXPECT_EQ(wise.progress.spells().in_slot(0, 4), "star_swarm");
}

TEST(ShopCounter, UnknownStockIsLeftOut) {
    Village v;
    wind::shop::ShopData data;
    data.sell_percent = 75;
    data.stock = {{wind::shop::StockKind::Item, "golden_apple", 0},
                  {wind::shop::StockKind::Spell, "no_such_spell", 10},
                  {wind::shop::StockKind::Item, "mp_potion", 0}};
    const auto counter = v.open(data);
    ASSERT_EQ(counter.rows(ShopTab::Buy).size(), 1u);
    EXPECT_EQ(counter.rows(ShopTab::Buy)[0].id, "mp_potion");
}

TEST(ShopCounter, AllBagItemsFitOneScrollingList) {
    Village v;
    v.bag.try_add(v.catalog, "slime_jelly", 99 + 5);  // 두 칸
    v.bag.try_add(v.catalog, "dagger", 2);
    const auto rows = v.open().rows(ShopTab::Sell);
    ASSERT_EQ(rows.size(), 4u);
    EXPECT_EQ(rows[0].max_count, 99);
    EXPECT_EQ(rows[1].source, 1u);  // 가방 칸 번호
}

}  // namespace
