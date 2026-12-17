// 이 파일은 무엇을 하나요?
// 이름 바꿈 표 읽기를 숙제 검사해요: 올바른 표, 없는 파일(빈 표), 틀린 이름, 이어지는 이름 거절, 저장소의 진짜 표.
#include "wind/save/save_alias_loader.hpp"

#include <gtest/gtest.h>

using nlohmann::json;
using wind::save::parse_save_aliases;

TEST(SaveAliasLoader, ReadsRenamesAndRemovals) {
    const auto result = parse_save_aliases(
        json{{"schema_version", 1}, {"items", {{"a", "b"}, {"gone", nullptr}}}, {"maps", {{"maps/a.json", "maps/b.json"}}}},
        "save_aliases.json");
    ASSERT_TRUE(result.ok());
    EXPECT_EQ(result.value->items.at("a"), "b");
    EXPECT_FALSE(result.value->items.at("gone").has_value());
    EXPECT_EQ(result.value->maps.at("maps/a.json"), "maps/b.json");
    EXPECT_TRUE(result.value->spells.empty());
}

TEST(SaveAliasLoader, RejectsBadTables) {
    const json none = json::object();
    const auto bad = [](const json& items, const json& maps) {
        return !parse_save_aliases(json{{"schema_version", 1}, {"items", items}, {"maps", maps}}, "f").ok();
    };
    EXPECT_TRUE(bad({{"a", 3}}, none));                              // 이름도 null도 아님
    EXPECT_TRUE(bad({{"a", ""}}, none));                             // 빈 이름
    EXPECT_TRUE(bad({{"a", "b"}, {"b", "c"}}, none));                // 이어지는 이름
    EXPECT_TRUE(bad({{"a", "b"}, {"b", "a"}}, none));                // 빙빙 도는 이름
    EXPECT_TRUE(bad(json::array({1}), none));                        // 표가 아님
    EXPECT_TRUE(bad(none, {{"maps/a.json", "../secret.json"}}));  // 콘텐츠 폴더 밖
    EXPECT_FALSE(parse_save_aliases(json{{"schema_version", 2}}, "f").ok());
    EXPECT_FALSE(parse_save_aliases(json::array(), "f").ok());
}

TEST(SaveAliasLoader, MissingFileIsAnEmptyTable) {
    const auto result = wind::save::load_save_aliases("no_such_content_folder");
    ASSERT_TRUE(result.ok());
    EXPECT_TRUE(result.value->items.empty());
}

TEST(SaveAliasLoader, RepositoryTableIsValid) {
    EXPECT_TRUE(wind::save::load_save_aliases(WIND_TEST_CONTENT_DIR).ok());
}
