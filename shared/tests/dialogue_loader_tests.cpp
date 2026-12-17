// 이 파일은 무엇을 하나요?
// 대화 파일 읽기를 숙제 검사(테스트)해요. (18a)
// - 올바른 대본은 마디 이름이 번호로 이어져요
// - 끊긴 연결, 겹친 이름, 아무도 안 가는 마디, 끝낼 수 없는 대화, 너무 긴 글은 거절해요
// - 저장소의 진짜 대화 파일이 모두 검사를 통과해요
#include "wind/content/dialogue_loader.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <string>
#include <string_view>

namespace {

using nlohmann::json;
using wind::content::parse_dialogue;

// 인사 -> 질문(선택지 2개) -> 마을 이야기 -> 다시 질문
json make_dialogue() {
    return json{{"schema_version", 1},
                {"id", "test"},
                {"start", "hello"},
                {"nodes",
                 {{{"id", "hello"}, {"text", "안녕!"}, {"next", "ask"}},
                  {{"id", "ask"},
                   {"text", "뭐가 궁금해?"},
                   {"choices", {{{"text", "마을"}, {"next", "town"}}, {{"text", "안녕"}}}}},
                  {{"id", "town"}, {"text", "좋은 곳이야."}, {"next", "ask"}}}}};
}

bool has_error_at(const wind::content::LoadResult<wind::story::Dialogue>& result, std::string_view field) {
    return !result.ok() && std::ranges::any_of(result.errors, [field](const auto& e) { return e.field == field; });
}

TEST(DialogueLoader, ConnectsNodesByNumber) {
    const auto result = parse_dialogue(make_dialogue(), "d.json");
    ASSERT_TRUE(result.ok()) << wind::content::to_string(result.errors.front());
    const auto& d = *result.value;
    ASSERT_EQ(d.nodes.size(), 3u);
    EXPECT_EQ(d.start, 0u);
    EXPECT_EQ(d.nodes[0].next, 1u);
    ASSERT_EQ(d.nodes[1].choices.size(), 2u);
    EXPECT_EQ(d.nodes[1].choices[0].next, 2u);
    EXPECT_FALSE(d.nodes[1].choices[1].next.has_value());  // "안녕"은 대화 끝
    EXPECT_EQ(d.nodes[2].next, 1u);                         // 앞으로 되돌아가도 괜찮아요 (끝낼 길이 있으니까)
}

TEST(DialogueLoader, RejectsBrokenLinks) {
    auto doc = make_dialogue();
    doc["nodes"][0]["next"] = "nowhere";
    doc["nodes"][1]["choices"][0]["next"] = "lost";
    const auto result = parse_dialogue(doc, "d.json");
    EXPECT_TRUE(has_error_at(result, "nodes[0].next"));
    EXPECT_TRUE(has_error_at(result, "nodes[1].choices[0].next"));

    auto bad_start = make_dialogue();
    bad_start["start"] = "nowhere";
    EXPECT_TRUE(has_error_at(parse_dialogue(bad_start, "d.json"), "start"));
}

TEST(DialogueLoader, RejectsDuplicateNodeIds) {
    auto doc = make_dialogue();
    doc["nodes"][2]["id"] = "hello";
    EXPECT_TRUE(has_error_at(parse_dialogue(doc, "d.json"), "nodes[2].id"));
}

TEST(DialogueLoader, RejectsUnreachableNode) {
    auto doc = make_dialogue();
    doc["nodes"].push_back({{"id", "alone"}, {"text", "아무도 안 와..."}});
    EXPECT_TRUE(has_error_at(parse_dialogue(doc, "d.json"), "nodes[3]"));
}

TEST(DialogueLoader, RejectsDialogueThatCanNeverEnd) {
    auto doc = make_dialogue();
    doc["nodes"][1]["choices"][1]["next"] = "hello";  // 나가는 길을 막으면 영원히 빙빙
    EXPECT_TRUE(has_error_at(parse_dialogue(doc, "d.json"), "nodes[0]"));
}

TEST(DialogueLoader, RejectsBadChoices) {
    auto one = make_dialogue();
    one["nodes"][1]["choices"].erase(1);  // 선택지 1개
    EXPECT_TRUE(has_error_at(parse_dialogue(one, "d.json"), "nodes[1].choices"));

    auto five = make_dialogue();
    for (int i = 0; i < 3; ++i) five["nodes"][1]["choices"].push_back({{"text", "또"}});  // 5개
    EXPECT_TRUE(has_error_at(parse_dialogue(five, "d.json"), "nodes[1].choices"));

    auto both = make_dialogue();
    both["nodes"][1]["next"] = "town";  // 선택지와 next를 같이
    EXPECT_TRUE(has_error_at(parse_dialogue(both, "d.json"), "nodes[1].next"));
}

TEST(DialogueLoader, RejectsBadShapes) {
    auto long_text = make_dialogue();
    long_text["nodes"][0]["text"] = std::string(301, 'a');
    EXPECT_TRUE(has_error_at(parse_dialogue(long_text, "d.json"), "nodes[0].text"));

    auto empty = make_dialogue();
    empty["nodes"] = json::array();
    EXPECT_TRUE(has_error_at(parse_dialogue(empty, "d.json"), "nodes"));

    auto not_object = make_dialogue();
    not_object["nodes"][0] = 3;
    EXPECT_FALSE(parse_dialogue(not_object, "d.json").ok());

    auto version = make_dialogue();
    version["schema_version"] = 99;
    EXPECT_FALSE(parse_dialogue(version, "d.json").ok());
    EXPECT_FALSE(parse_dialogue(json(3), "d.json").ok());
}

TEST(DialogueLoader, RejectsPathOutsideContent) {
    EXPECT_FALSE(wind::content::load_dialogue_file(WIND_TEST_CONTENT_DIR, "../CMakeLists.txt").ok());
}

TEST(DialogueLoader, RepositoryDialoguesAreValid) {
    int files = 0;
    const auto folder = std::filesystem::path(WIND_TEST_CONTENT_DIR) / "dialogue";
    for (const auto& entry : std::filesystem::directory_iterator(folder)) {
        const std::string path = "dialogue/" + entry.path().filename().string();
        const auto result = wind::content::load_dialogue_file(WIND_TEST_CONTENT_DIR, path);
        ASSERT_TRUE(result.ok()) << wind::content::to_string(result.errors.front());
        ++files;
    }
    EXPECT_GE(files, 3);  // 마을 사람 셋
}

// 상점 열기 (18b): 끝나는 마디에만 붙일 수 있어요
TEST(DialogueLoader, OnlyTheLastWordsOpenAShop) {
    auto doc = make_dialogue();
    doc["nodes"][2].erase("next");
    doc["nodes"][2]["opens"] = "shop";
    const auto result = parse_dialogue(doc, "d.json");
    ASSERT_TRUE(result.ok());
    EXPECT_TRUE(result.value->nodes[2].opens_shop);
    EXPECT_FALSE(result.value->nodes[0].opens_shop);

    doc["nodes"][2]["opens"] = "bank";
    EXPECT_TRUE(has_error_at(parse_dialogue(doc, "d.json"), "nodes[2].opens"));
    auto with_next = make_dialogue();
    with_next["nodes"][2]["opens"] = "shop";  // next가 있어요
    EXPECT_TRUE(has_error_at(parse_dialogue(with_next, "d.json"), "nodes[2].opens"));
}

}  // namespace
