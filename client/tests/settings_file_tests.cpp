// 이 파일은 무엇을 하나요?
// settings.json 읽기·쓰기(17b)를 숙제 검사해요:
// 되돌아오기, 틀린 칸만 기본값, 키 설정 겹침·고정 키, 망가진 파일·큰 파일·다른 형식 번호, 없는 파일.
#include "game/settings/settings_file.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>

namespace {

using nlohmann::json;
using wind::engine::Key;
using wind::game::GameSettings;
using wind::game::KeyBindingSet;
using wind::game::load_settings;
using wind::game::save_settings;
using wind::game::settings_from_json;
using wind::game::settings_to_json;
using wind::game::SettingsLoad;
using wind::game::WindowMode;
using Status = SettingsLoad::Status;

// 테스트마다 비운 임시 폴더
class SettingsFileTest : public ::testing::Test {
protected:
    void SetUp() override {
        dir_ = std::filesystem::temp_directory_path() /
               ("wind_settings_" + std::string(::testing::UnitTest::GetInstance()->current_test_info()->name()));
        std::filesystem::remove_all(dir_);
        std::filesystem::create_directories(dir_);
    }
    void TearDown() override { std::filesystem::remove_all(dir_); }
    [[nodiscard]] std::filesystem::path file() const { return dir_ / "settings.json"; }
    void write(const std::string& text) const {
        std::ofstream out(file(), std::ios::binary);
        out << text;
    }
    std::filesystem::path dir_;
};

GameSettings changed_settings() {
    GameSettings s;
    s.window_mode = WindowMode::Fullscreen;
    s.window_scale = 3;
    s.vsync = false;
    s.frame_limit = 144;
    s.shake_percent = 30;
    s.flash_percent = 0;
    s.master_volume = 50;
    s.music_volume = 20;
    s.effects_volume = 100;
    (void)s.keys.assign(0, 2, Key::P);   // 위로 셋째 칸 = P
    (void)s.keys.assign(6, 0, Key::K);   // 공격 = K (구르기와 맞바꿈)
    s.keys.clear(4, 0);                  // 달리기 비움
    return s;
}

TEST(SettingsFile, JsonRoundTripKeepsEverything) {
    const GameSettings s = changed_settings();
    std::vector<std::string> problems;
    EXPECT_EQ(settings_from_json(settings_to_json(s), problems), s);
    EXPECT_TRUE(problems.empty());
}

TEST_F(SettingsFileTest, SaveThenLoad) {
    std::string error;
    ASSERT_TRUE(save_settings(file(), changed_settings(), error)) << error;
    const auto loaded = load_settings(file());
    EXPECT_EQ(loaded.status, Status::Ok);
    EXPECT_EQ(loaded.settings, changed_settings());
}

TEST_F(SettingsFileTest, MissingFileGivesDefaults) {
    const auto loaded = load_settings(file());
    EXPECT_EQ(loaded.status, Status::Missing);
    EXPECT_EQ(loaded.settings, GameSettings{});
}

// 틀린 칸만 기본값으로, 맞는 칸은 그대로 (이유는 problems에)
TEST(SettingsFile, BadEntriesFallBackOneByOne) {
    json j = settings_to_json(changed_settings());
    j["display"]["window_scale"] = 99;       // 범위 밖
    j["display"]["frame_limit"] = 75;        // 목록에 없음
    j["display"]["window_mode"] = "huge";    // 모르는 모드
    j["accessibility"]["shake"] = "loud";    // 숫자가 아님
    j["audio"] = 5;                          // 묶음이 아님
    std::vector<std::string> problems;
    const GameSettings s = settings_from_json(j, problems);
    const GameSettings d;
    EXPECT_EQ(s.window_scale, d.window_scale);
    EXPECT_EQ(s.frame_limit, d.frame_limit);
    EXPECT_EQ(s.window_mode, d.window_mode);
    EXPECT_EQ(s.shake_percent, d.shake_percent);
    EXPECT_EQ(s.master_volume, d.master_volume);
    EXPECT_FALSE(s.vsync);             // 맞는 칸은 그대로
    EXPECT_EQ(s.flash_percent, 0);
    EXPECT_EQ(s.keys, changed_settings().keys);
    EXPECT_EQ(problems.size(), 5u);
}

// 키 설정은 한 칸이라도 틀리면 통째로 기본 (반쯤 섞이면 겹칠 수 있어서)
TEST(SettingsFile, BadKeysResetAllKeys) {
    for (const json& bad : {json{{"attack", {"esc"}}},              // 고정 키
                            json{{"attack", {"nope"}}},             // 모르는 이름
                            json{{"attack", {"j", "j"}}},           // 한 동작에 두 번
                            json{{"attack", {"q"}}},                // 마술 고르기 기본 키 Q와 겹침
                            json{{"attack", {"a", "b", "c", "d"}}},  // 칸이 넷
                            json{{"attack", 3}}}) {                  // 목록이 아님
        json j = settings_to_json(GameSettings{});
        j["keys"]["attack"] = bad["attack"];
        if (bad["attack"] == json{"q"}) j["keys"].erase("next_spell");  // 없는 동작은 기본 키 Q를 채워요 → 겹침
        std::vector<std::string> problems;
        const GameSettings s = settings_from_json(j, problems);
        EXPECT_EQ(s.keys, KeyBindingSet::defaults()) << bad.dump();
        EXPECT_EQ(problems.size(), 1u) << bad.dump();
    }
}

// 키 목록의 null = 빈 칸, 없는 동작 = 기본 키
TEST(SettingsFile, NullSlotsAndMissingActions) {
    const json j = {{"keys", {{"attack", {"p", nullptr, nullptr}}}}};
    std::vector<std::string> problems;
    const GameSettings s = settings_from_json(j, problems);
    EXPECT_TRUE(problems.empty());
    EXPECT_EQ(s.keys.key(6, 0), Key::P);
    EXPECT_EQ(s.keys.key(6, 1), Key::Unknown);
    EXPECT_EQ(s.keys.key(0, 0), Key::Up);  // 위로는 기본 키
}

TEST_F(SettingsFileTest, BrokenFilesNeverCrash) {
    for (const std::string text : {"", "{", "[1,2]", "null", "{\"settings_version\": 2}", "{\"display\": {}}"}) {
        write(text);
        const auto loaded = load_settings(file());
        EXPECT_EQ(loaded.status, Status::Unreadable) << text;
        EXPECT_EQ(loaded.settings, GameSettings{}) << text;
        EXPECT_FALSE(loaded.problems.empty()) << text;
    }
}

TEST_F(SettingsFileTest, TooLargeFileIsNotRead) {
    write("{\"settings_version\": 1, \"pad\": \"" + std::string(wind::game::kMaxSettingsBytes, 'x') + "\"}");
    EXPECT_EQ(load_settings(file()).status, Status::Unreadable);
}

TEST_F(SettingsFileTest, RepairedWhenSomeEntriesAreBad) {
    write(R"({"settings_version": 1, "display": {"vsync": "yes"}, "audio": {"music": 30}})");
    const auto loaded = load_settings(file());
    EXPECT_EQ(loaded.status, Status::Repaired);
    EXPECT_TRUE(loaded.settings.vsync);  // 기본값
    EXPECT_EQ(loaded.settings.music_volume, 30);
}

}  // namespace
