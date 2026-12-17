// 이 파일은 무엇을 하나요?
// 퀘스트 목록 읽기를 숙제 검사해요. (18c) 올바른 목록, 틀린 칸의 주소, 저장소의 진짜 파일.
#include "wind/content/quest_loader.hpp"

#include <gtest/gtest.h>

#include <algorithm>

namespace {

using nlohmann::json;
using wind::content::parse_quest_catalog;

json make_catalog() {
    return json::parse(R"({ "schema_version": 1, "quests": [
        { "id": "first", "name": "첫째", "summary": "하나", "kind": "defeat",
          "targets": [ { "id": "slime", "label": "슬라임", "count": 3 } ], "reward": { "runes": 10 } },
        { "id": "second", "name": "둘째", "summary": "둘", "after": "first", "kind": "talk",
          "targets": [ { "id": "moka", "label": "모카" } ],
          "reward": { "items": [ { "item": "potion", "count": 2 } ] } } ] })");
}

bool has_error_at(const json& doc, std::string_view field) {
    const auto result = parse_quest_catalog(doc, "q.json");
    return !result.ok() && std::ranges::any_of(result.errors, [&](const auto& e) { return e.field == field; });
}

TEST(QuestLoader, ReadsQuestsInOrder) {
    const auto result = parse_quest_catalog(make_catalog(), "q.json");
    ASSERT_TRUE(result.ok()) << wind::content::to_string(result.errors.front());
    ASSERT_EQ(result.value->all().size(), 2u);
    const auto& second = result.value->all()[1];
    EXPECT_EQ(second.after, "first");
    EXPECT_EQ(second.kind, wind::quest::QuestKind::Talk);
    EXPECT_EQ(second.targets[0].count, 1);
    EXPECT_EQ(second.reward.items[0].count, 2);
    EXPECT_EQ(result.value->find("nope"), nullptr);
}

TEST(QuestLoader, RejectsBrokenQuests) {
    auto doc = make_catalog();
    doc["quests"][0]["after"] = "second";  // 뒤에 적힌 퀘스트: 서로 기다릴 수 있어요
    EXPECT_TRUE(has_error_at(doc, "quests[0].after"));
    doc = make_catalog();
    doc["quests"][1]["id"] = "first";
    EXPECT_TRUE(has_error_at(doc, "quests[1].id"));
    doc = make_catalog();
    doc["quests"][0]["kind"] = "dance";
    EXPECT_TRUE(has_error_at(doc, "quests[0].kind"));
    doc = make_catalog();
    doc["quests"][0]["targets"] = json::array();
    EXPECT_TRUE(has_error_at(doc, "quests[0].targets"));
    doc = make_catalog();
    doc["quests"][0]["targets"][0]["count"] = 0;
    EXPECT_TRUE(has_error_at(doc, "quests[0].targets[0].count"));
    doc = make_catalog();
    doc["quests"][1]["targets"][0]["count"] = 2;  // 대화는 한 번이면 돼요
    EXPECT_TRUE(has_error_at(doc, "quests[1].targets[0].count"));
    doc = make_catalog();
    doc["quests"][0]["reward"] = json::object();
    EXPECT_TRUE(has_error_at(doc, "quests[0].reward"));
    doc = make_catalog();
    doc["quests"][1]["kind"] = "visit";
    doc["quests"][1]["targets"][0]["id"] = "../secret.json";
    EXPECT_TRUE(has_error_at(doc, "quests[1].targets[0].id"));
    EXPECT_FALSE(parse_quest_catalog(json(3), "q.json").ok());
}

TEST(QuestLoader, RepositoryCatalogHasEveryKind) {
    const auto result = wind::content::load_quest_catalog(WIND_TEST_CONTENT_DIR);
    ASSERT_TRUE(result.ok()) << wind::content::to_string(result.errors.front());
    for (const auto kind : {wind::quest::QuestKind::Defeat, wind::quest::QuestKind::Collect,
                            wind::quest::QuestKind::Talk, wind::quest::QuestKind::Visit}) {
        EXPECT_TRUE(std::ranges::any_of(result.value->all(), [&](const auto& q) { return q.kind == kind; }));
    }
}

}  // namespace
