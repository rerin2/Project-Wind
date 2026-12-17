// 이 파일은 무엇을 하나요?
// 소리 목록(content/audio/sounds.json) 검사가 맞게 동작하는지 테스트해요. (17c)
// - 올바른 목록은 통과하고, 빠진 칸은 기본값이 들어가나
// - id 모양·중복, 파일 위치(폴더 밖, .wav가 아님), 숫자 범위, 버전이 틀리면 거절하나
// - 저장소의 진짜 목록도 통과하고, 적힌 WAV 파일이 정말 있나
#include "engine/audio/sound_catalog_loader.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <string_view>

namespace {

using nlohmann::json;
using wind::engine::parse_sound_catalog;

json make_catalog() {
    return json{{"schema_version", 1},
                {"sounds",
                 {{{"id", "ui_move"}, {"file", "audio/sfx/ui_move.wav"}, {"volume", 0.5}, {"max_voices", 2},
                   {"pitch_jitter", 0.04}},
                  {{"id", "ui_back"}, {"file", "audio/sfx/ui_back.wav"}}}},
                {"music", {{{"id", "title"}, {"file", "audio/music/title.wav"}, {"volume", 0.7}}}}};
}

bool has_error_at(const std::vector<wind::content::ContentError>& errors, std::string_view field) {
    return std::ranges::any_of(errors, [field](const auto& e) { return e.field == field; });
}

std::string first_error(const wind::content::LoadResult<wind::engine::SoundCatalog>& result) {
    return result.errors.empty() ? "" : wind::content::to_string(result.errors[0]);
}

// 올바른 목록: 적은 값은 그대로, 안 적은 값은 기본값 (volume 1, max_voices 4, pitch_jitter 0)
TEST(SoundCatalogLoader, ParsesSoundsAndMusicWithDefaults) {
    const auto result = parse_sound_catalog(make_catalog(), "audio/sounds.json");
    ASSERT_TRUE(result.ok()) << first_error(result);
    const auto& c = *result.value;
    ASSERT_EQ(c.sounds.size(), 2u);
    ASSERT_EQ(c.music.size(), 1u);
    EXPECT_EQ(c.sounds[0].file, "audio/sfx/ui_move.wav");
    EXPECT_FLOAT_EQ(c.sounds[0].volume, 0.5f);
    EXPECT_EQ(c.sounds[0].max_voices, 2);
    EXPECT_FLOAT_EQ(c.sounds[0].pitch_jitter, 0.04f);
    EXPECT_FLOAT_EQ(c.sounds[1].volume, 1.0f);
    EXPECT_EQ(c.sounds[1].max_voices, 4);
    EXPECT_FLOAT_EQ(c.sounds[1].pitch_jitter, 0.0f);
    EXPECT_FLOAT_EQ(c.music[0].volume, 0.7f);
    EXPECT_EQ(c.find_sound("ui_back"), 1u);
    EXPECT_EQ(c.find_music("title"), 0u);
    EXPECT_FALSE(c.find_sound("title"));  // 음악 id는 효과음 목록에 없어요
}

// 목록이 없어도 돼요 (빈 목록)
TEST(SoundCatalogLoader, ListsAreOptional) {
    const auto result = parse_sound_catalog(json{{"schema_version", 1}}, "audio/sounds.json");
    ASSERT_TRUE(result.ok()) << first_error(result);
    EXPECT_TRUE(result.value->sounds.empty());
    EXPECT_TRUE(result.value->music.empty());
}

// 틀린 칸은 어느 줄의 어느 칸인지 알려 주고 목록 전체를 쓰지 않아요
TEST(SoundCatalogLoader, RejectsBadFields) {
    struct Case {
        const char* key;
        json value;
    };
    const Case cases[] = {
        {"id", "UI Move"},          // 대문자·띄어쓰기
        {"id", std::string(33, 'a')},  // 너무 길어요
        {"file", "../secret.wav"},  // 콘텐츠 폴더 밖
        {"file", "audio/sfx/ui_move.ogg"},  // WAV가 아님
        {"volume", 1.5},
        {"max_voices", 0},
        {"max_voices", 9},
        {"pitch_jitter", 0.5},
    };
    for (const auto& c : cases) {
        json doc = make_catalog();
        doc["sounds"][0][c.key] = c.value;
        const auto result = parse_sound_catalog(doc, "audio/sounds.json");
        EXPECT_FALSE(result.ok()) << c.key << " = " << c.value.dump();
        EXPECT_TRUE(has_error_at(result.errors, std::string("sounds[0].") + c.key)) << c.key << ": " << first_error(result);
    }
}

TEST(SoundCatalogLoader, RejectsDuplicateIdsAndMissingFields) {
    json doc = make_catalog();
    doc["sounds"][1]["id"] = "ui_move";  // 같은 id 두 번
    EXPECT_FALSE(parse_sound_catalog(doc, "audio/sounds.json").ok());
    json missing = make_catalog();
    missing["music"][0].erase("file");
    const auto result = parse_sound_catalog(missing, "audio/sounds.json");
    EXPECT_FALSE(result.ok());
    EXPECT_TRUE(has_error_at(result.errors, "music[0].file")) << first_error(result);
}

TEST(SoundCatalogLoader, RejectsUnknownSchemaVersionAndHugeLists) {
    json doc = make_catalog();
    doc["schema_version"] = 2;
    EXPECT_FALSE(parse_sound_catalog(doc, "audio/sounds.json").ok());
    json huge = json{{"schema_version", 1}, {"music", json::array()}};
    for (std::size_t i = 0; i <= wind::engine::kMaxMusicDefs; ++i) {
        huge["music"].push_back({{"id", "m" + std::to_string(i)}, {"file", "audio/music/a.wav"}});
    }
    EXPECT_FALSE(parse_sound_catalog(huge, "audio/sounds.json").ok());
}

TEST(SoundCatalogLoader, RejectsCatalogPathOutsideContent) {
    EXPECT_FALSE(wind::engine::load_sound_catalog_file(WIND_TEST_CONTENT_DIR, "../sounds.json").ok());
}

// 저장소의 진짜 목록: 통과하고, 메뉴 소리 3개와 음악 4곡이 있고, 파일이 정말 있어요
TEST(SoundCatalogLoader, RepositoryCatalogIsValid) {
    const auto result = wind::engine::load_sound_catalog_file(WIND_TEST_CONTENT_DIR, "audio/sounds.json");
    ASSERT_TRUE(result.ok()) << first_error(result);
    for (const char* id : {"ui_move", "ui_confirm", "ui_back"}) EXPECT_TRUE(result.value->find_sound(id)) << id;
    for (const char* id : {"title", "meadow", "forest", "cave"}) EXPECT_TRUE(result.value->find_music(id)) << id;
    const std::filesystem::path root(WIND_TEST_CONTENT_DIR);
    for (const auto& s : result.value->sounds) EXPECT_TRUE(std::filesystem::exists(root / s.file)) << s.file;
    for (const auto& m : result.value->music) EXPECT_TRUE(std::filesystem::exists(root / m.file)) << m.file;
}

}  // namespace
