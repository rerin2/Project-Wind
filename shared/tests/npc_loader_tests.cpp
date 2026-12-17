// 이 파일은 무엇을 하나요?
// NPC 설명 파일 읽기를 숙제 검사(테스트)해요. (18a)
// - 올바른 파일, 빠진 칸, 폴더 밖 파일, 그리고 저장소의 진짜 NPC 파일들
#include "wind/content/npc_loader.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <string>
#include <string_view>

namespace {

using nlohmann::json;
using wind::content::parse_npc;

json make_npc() {
    return json{{"schema_version", 1},
                {"id", "test"},
                {"name", "시험이"},
                {"sprite", {{"image", "npcs/t.bmp"}, {"frame", {32, 48}}, {"origin", {16, 46}}}},
                {"portrait", "npcs/t_face.bmp"},
                {"dialogue", "dialogue/t.json"}};
}

bool has_error_at(const std::vector<wind::content::ContentError>& errors, std::string_view field) {
    return std::ranges::any_of(errors, [field](const auto& e) { return e.field == field; });
}

TEST(NpcLoader, ParsesNpc) {
    const auto result = parse_npc(make_npc(), "n.json");
    ASSERT_TRUE(result.ok()) << wind::content::to_string(result.errors.front());
    EXPECT_EQ(result.value->name, "시험이");
    EXPECT_EQ(result.value->sprite.origin_y, 46);
    EXPECT_EQ(result.value->portrait, "npcs/t_face.bmp");
    EXPECT_EQ(result.value->dialogue, "dialogue/t.json");
}

TEST(NpcLoader, RejectsMissingAndOutsideFields) {
    auto doc = make_npc();
    doc.erase("name");
    doc["portrait"] = "../evil.bmp";
    doc["dialogue"] = "C:/evil.json";
    const auto result = parse_npc(doc, "n.json");
    EXPECT_FALSE(result.ok());
    EXPECT_TRUE(has_error_at(result.errors, "name"));
    EXPECT_TRUE(has_error_at(result.errors, "portrait"));
    EXPECT_TRUE(has_error_at(result.errors, "dialogue"));
    EXPECT_FALSE(parse_npc(json::array(), "n.json").ok());
}

TEST(NpcLoader, RepositoryNpcsAreValidAndPicturesExist) {
    const std::filesystem::path root(WIND_TEST_CONTENT_DIR);
    int files = 0;
    for (const auto& entry : std::filesystem::directory_iterator(root / "npcs")) {
        if (entry.path().extension() != ".json") continue;
        const std::string path = "npcs/" + entry.path().filename().string();
        const auto result = wind::content::load_npc_file(root, path);
        ASSERT_TRUE(result.ok()) << wind::content::to_string(result.errors.front());
        EXPECT_TRUE(std::filesystem::exists(root / result.value->sprite.image)) << path;
        EXPECT_TRUE(std::filesystem::exists(root / result.value->portrait)) << path;
        EXPECT_TRUE(std::filesystem::exists(root / result.value->dialogue)) << path;
        ++files;
    }
    EXPECT_GE(files, 3);
}

TEST(NpcLoader, ShopIsOptionalAndStaysInsideTheContentFolder) {
    EXPECT_EQ(parse_npc(make_npc(), "n.json").value->shop, "");
    auto doc = make_npc();
    doc["shop"] = "shops/t.json";
    EXPECT_EQ(parse_npc(doc, "n.json").value->shop, "shops/t.json");
    doc["shop"] = "../t.json";
    EXPECT_FALSE(parse_npc(doc, "n.json").ok());
}

}  // namespace
