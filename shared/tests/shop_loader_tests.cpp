// 이 파일은 무엇을 하나요?
// 상점 파일 읽기를 숙제 검사해요. (18b) 올바른 상점, 틀린 상품·비율·겹침 거절, 저장소의 진짜 상점 파일.
#include "wind/content/shop_loader.hpp"

#include <gtest/gtest.h>

#include <filesystem>

namespace {

using nlohmann::json;
using wind::content::parse_shop;
using wind::shop::StockKind;

json make_shop() {
    return json{{"schema_version", 1},
                {"id", "t"},
                {"title", "시험 가게"},
                {"sell_percent", 75},
                {"stock", {{{"item", "hp_potion"}}, {{"spell", "moon_blade"}, {"price", 500}}}}};
}

TEST(ShopLoader, ReadsItemsAndSpells) {
    const auto result = parse_shop(make_shop(), "s.json");
    ASSERT_TRUE(result.ok()) << wind::content::to_string(result.errors.front());
    EXPECT_EQ(result.value->sell_percent, 75);
    ASSERT_EQ(result.value->stock.size(), 2u);
    EXPECT_EQ(result.value->stock[0].kind, StockKind::Item);
    EXPECT_EQ(result.value->stock[1].kind, StockKind::Spell);
    EXPECT_EQ(result.value->stock[1].price, 500);
}

TEST(ShopLoader, RejectsBrokenShops) {
    const auto fails = [](auto change) {
        auto doc = make_shop();
        change(doc);
        return !parse_shop(doc, "s.json").ok();
    };
    EXPECT_TRUE(fails([](json& d) { d["sell_percent"] = 101; }));  // 산 값보다 비싸게 사 주면 룬이 끝없이 늘어요
    EXPECT_TRUE(fails([](json& d) { d["sell_percent"] = -1; }));
    EXPECT_TRUE(fails([](json& d) { d["stock"] = json::array(); }));
    EXPECT_TRUE(fails([](json& d) { d["stock"][0]["spell"] = "x"; }));       // 아이템이면서 마술
    EXPECT_TRUE(fails([](json& d) { d["stock"][0].erase("item"); }));        // 둘 다 아님
    EXPECT_TRUE(fails([](json& d) { d["stock"][0]["price"] = 5; }));         // 아이템 값은 도감에만
    EXPECT_TRUE(fails([](json& d) { d["stock"][1].erase("price"); }));       // 마술에는 값이 꼭
    EXPECT_TRUE(fails([](json& d) { d["stock"][1]["price"] = 0; }));
    EXPECT_TRUE(fails([](json& d) { d["stock"].push_back({{"item", "hp_potion"}}); }));  // 두 번
    EXPECT_TRUE(fails([](json& d) { d["stock"][0] = 3; }));
    EXPECT_FALSE(parse_shop(json::array(), "s.json").ok());
}

TEST(ShopLoader, RepositoryShopsAreValid) {
    int count = 0;
    for (const auto& entry : std::filesystem::directory_iterator(std::filesystem::path(WIND_TEST_CONTENT_DIR) / "shops")) {
        const auto path = "shops/" + entry.path().filename().string();
        const auto result = wind::content::load_shop_file(WIND_TEST_CONTENT_DIR, path);
        EXPECT_TRUE(result.ok()) << path;
        ++count;
    }
    EXPECT_GT(count, 0);
}

}  // namespace
