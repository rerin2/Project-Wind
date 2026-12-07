// 클라이언트 명령줄 옵션 파싱의 기본값·정상값·오류 입력을 검사한다.
#include "app/client_options.hpp"

#include <gtest/gtest.h>

#include <initializer_list>
#include <vector>

namespace {

using wind::client::parse_client_options;

// 테스트에서 인자 목록을 간단히 넘기기 위한 도우미
wind::client::ClientParseResult parse(std::initializer_list<std::string_view> args) {
    const std::vector<std::string_view> list(args);
    return parse_client_options(list);
}

// 인자가 없으면 창 크기는 비어 있고(설정 파일대로, 17b), 프레임 제한 없음이 기본값이다.
TEST(ClientOptions, DefaultsWhenNoArguments) {
    const auto result = parse({});
    ASSERT_TRUE(result.options.has_value());
    EXPECT_FALSE(result.options->window_width.has_value());
    EXPECT_FALSE(result.options->window_height.has_value());
    EXPECT_TRUE(result.options->settings_dir.empty());
    EXPECT_FALSE(result.options->max_frames.has_value());
}

// 설정 폴더 (17b): 시험 실행이 진짜 settings.json을 건드리지 않게
TEST(ClientOptions, ParsesSettingsDir) {
    const auto result = parse({"--settings-dir", "D:/tmp/settings"});
    ASSERT_TRUE(result.options.has_value()) << result.error;
    EXPECT_EQ(result.options->settings_dir, std::filesystem::path("D:/tmp/settings"));
}

// --press는 키 이름표의 모든 키를 받아요 (17b): 글자·숫자·ctrl, 모르는 이름은 거절
TEST(ClientOptions, PressAcceptsEveryNamedKey) {
    EXPECT_TRUE(parse({"--press", "p@10", "--press", "0@11", "--press", "ctrl@12"}).options.has_value());
    EXPECT_FALSE(parse({"--press", "P@10"}).options.has_value());
    EXPECT_FALSE(parse({"--press", "f9@10"}).options.has_value());
}

// 모든 옵션을 한 번에 지정하면 각각 반영되어야 한다.
TEST(ClientOptions, ParsesAllOptions) {
    const auto result = parse(
        {"--width", "800", "--height", "600", "--max-frames", "10", "--log-level", "warn"});
    ASSERT_TRUE(result.options.has_value()) << result.error;
    EXPECT_EQ(result.options->window_width, 800u);
    EXPECT_EQ(result.options->window_height, 600u);
    EXPECT_EQ(result.options->max_frames, 10u);
    EXPECT_EQ(result.options->log_level, wind::log::Level::Warn);
}

// 자료 폴더와 맵 위치를 바꿀 수 있어야 하고, 맵 위치의 '\'는 '/'로 정리돼야 해요.
TEST(ClientOptions, ParsesContentDirAndMap) {
    const auto result = parse({"--content-dir", "D:/wind/content", "--map", "maps\\other.json"});
    ASSERT_TRUE(result.options.has_value()) << result.error;
    EXPECT_EQ(result.options->content_dir, std::filesystem::path("D:/wind/content"));
    EXPECT_EQ(result.options->map, "maps/other.json");
}

// 맵 위치가 자료 폴더 밖("..")이나 다른 드라이브("C:")를 가리키면 거절해야 해요.
TEST(ClientOptions, RejectsMapOutsideContent) {
    EXPECT_FALSE(parse({"--map", "../secret.json"}).options.has_value());
    EXPECT_FALSE(parse({"--map", "C:/maps/a.json"}).options.has_value());
}

// 범위 밖 창 크기, 0프레임, 잘못된 수준, 알 수 없는 인자, 값 누락은 모두 거부한다.
TEST(ClientOptions, RejectsInvalidValues) {
    EXPECT_FALSE(parse({"--width", "100"}).options.has_value());
    EXPECT_FALSE(parse({"--height", "99999"}).options.has_value());
    EXPECT_FALSE(parse({"--max-frames", "0"}).options.has_value());
    EXPECT_FALSE(parse({"--log-level", "loud"}).options.has_value());
    EXPECT_FALSE(parse({"--unknown", "1"}).options.has_value());
    EXPECT_FALSE(parse({"--width"}).options.has_value());
}

// 스크린샷 시험용 옵션: 몇 번째 장에서 찍을지, 어디에 저장할지
TEST(ClientOptions, ParsesScreenshotOptions) {
    const auto result =
        parse({"--screenshot-at", "60", "--screenshot-at", "66", "--screenshot-dir", "D:/shots"});
    ASSERT_TRUE(result.options.has_value()) << result.error;
    EXPECT_EQ(result.options->screenshot_at, (std::vector<std::uint64_t>{60, 66}));
    EXPECT_EQ(result.options->screenshot_dir, std::filesystem::path("D:/shots"));
    EXPECT_FALSE(parse({"--screenshot-at", "0"}).options.has_value());
}

// 성능 시험 옵션: 0~4000만 받아요.
TEST(ClientOptions, ParsesFxStress) {
    const auto result = parse({"--fx-stress", "2000"});
    ASSERT_TRUE(result.options.has_value()) << result.error;
    EXPECT_EQ(result.options->fx_stress, 2000u);
    EXPECT_FALSE(parse({"--fx-stress", "5000"}).options.has_value());
}

// 빛 성능 시험 옵션: 0~64만 받아요.
TEST(ClientOptions, ParsesLightStress) {
    const auto result = parse({"--light-stress", "32"});
    ASSERT_TRUE(result.options.has_value()) << result.error;
    EXPECT_EQ(result.options->light_stress, 32u);
    EXPECT_FALSE(parse({"--light-stress", "65"}).options.has_value());
}

// 시험용 자동 이동: 네 방향 이름만 받아요.
TEST(ClientOptions, ParsesAutoMove) {
    const auto result = parse({"--auto-move", "left"});
    ASSERT_TRUE(result.options.has_value()) << result.error;
    EXPECT_EQ(result.options->auto_move, wind::world::Direction::Left);
    EXPECT_FALSE(parse({"--auto-move", "sideways"}).options.has_value());
}

// 시작 시각과 날씨: 시각은 0 이상 24 미만의 숫자만
TEST(ClientOptions, ParsesTimeAndWeather) {
    const auto result = parse({"--time", "18.5", "--weather", "rain"});
    ASSERT_TRUE(result.options.has_value()) << result.error;
    EXPECT_EQ(result.options->start_hour, 18.5f);
    EXPECT_EQ(result.options->start_weather, "rain");
    EXPECT_FALSE(parse({"--time", "24"}).options.has_value());
    EXPECT_FALSE(parse({"--time", "noon"}).options.has_value());
    EXPECT_FALSE(parse({"--time", "-1"}).options.has_value());
}

// 시험용 키 누르고 있기: "shift@30-200". 끝이 시작보다 앞이거나 모르는 키면 거절해요.
TEST(ClientOptions, ParsesHold) {
    const auto result = parse({"--hold", "shift@30-200"});
    ASSERT_TRUE(result.options.has_value()) << result.error;
    ASSERT_EQ(result.options->holds.size(), 1u);
    EXPECT_EQ(result.options->holds[0].key, "shift");
    EXPECT_EQ(result.options->holds[0].from, 30u);
    EXPECT_EQ(result.options->holds[0].to, 200u);
    EXPECT_FALSE(parse({"--hold", "shift@200-30"}).options.has_value());
    EXPECT_FALSE(parse({"--hold", "f9@1-2"}).options.has_value());  // 키 이름표에 없는 키 (ctrl은 17b부터 돼요)
    EXPECT_FALSE(parse({"--hold", "shift@30"}).options.has_value());
}

// 접근성 (10b): 흔들림·번쩍임 세기 0~1. 안 주면 비어 있어요(설정 파일대로, 17b), 0이면 끔.
// 범위 밖이나 숫자가 아니면 거절해요.
TEST(ClientOptions, ParsesFeelStrengths) {
    const auto plain = parse({});
    ASSERT_TRUE(plain.options.has_value());
    EXPECT_FALSE(plain.options->shake.has_value());
    EXPECT_FALSE(plain.options->flash.has_value());

    const auto result = parse({"--shake", "0", "--flash", "0.5"});
    ASSERT_TRUE(result.options.has_value()) << result.error;
    EXPECT_FLOAT_EQ(*result.options->shake, 0.0f);
    EXPECT_FLOAT_EQ(*result.options->flash, 0.5f);

    EXPECT_FALSE(parse({"--shake", "1.5"}).options.has_value());
    EXPECT_FALSE(parse({"--flash", "-0.1"}).options.has_value());
    EXPECT_FALSE(parse({"--shake", "lots"}).options.has_value());
    EXPECT_FALSE(parse({"--flash", "nan"}).options.has_value());
}

}  // namespace

// 13c: 시험용 시작 룬 (--runes). 범위 밖이나 숫자가 아니면 거절해요.
TEST(ClientOptions, ParsesStartRunes) {
    const auto result = parse({"--runes", "500"});
    ASSERT_TRUE(result.options.has_value()) << result.error;
    EXPECT_EQ(result.options->start_runes, 500);
    EXPECT_FALSE(parse({"--runes", "-1"}).options.has_value());
    EXPECT_FALSE(parse({"--runes", "1000000000"}).options.has_value());
    EXPECT_FALSE(parse({"--runes", "lots"}).options.has_value());
    EXPECT_EQ(parse({}).options->start_runes, 0);
}

// 시험용 --learn·--stat (15b): 안전한 id만, 능력치 이름=1~60만
TEST(ClientOptions, ParsesLearnAndStat) {
    const auto result = parse({"--learn", "moon_blade", "--learn", "star_swarm", "--stat", "intelligence=20",
                               "--stat", "strength=14"});
    ASSERT_TRUE(result.options.has_value()) << result.error;
    ASSERT_EQ(result.options->learn_spells.size(), 2u);
    EXPECT_EQ(result.options->learn_spells[1], "star_swarm");
    using wind::progression::StatId;
    EXPECT_EQ(result.options->start_stats[StatId::Intelligence], 20);
    EXPECT_EQ(result.options->start_stats[StatId::Strength], 14);
    EXPECT_EQ(result.options->start_stats[StatId::Vigor], 10);  // 나머지는 시작값
    EXPECT_FALSE(parse({"--learn", "../maps/x"}).options.has_value());  // 폴더 밖으로 못 나가요
    EXPECT_FALSE(parse({"--learn", "Moon"}).options.has_value());
    EXPECT_FALSE(parse({"--stat", "intelligence=61"}).options.has_value());
    EXPECT_FALSE(parse({"--stat", "luck=20"}).options.has_value());
    EXPECT_FALSE(parse({"--stat", "intelligence"}).options.has_value());
}

// 저장 옵션 (16b): 슬롯 1~3, 저장 폴더, 값 없는 --new-game. 시험용 시작 옵션이 있는지
TEST(ClientOptions, ParsesSaveOptions) {
    const auto defaults = parse({});
    ASSERT_TRUE(defaults.options.has_value());
    EXPECT_EQ(defaults.options->save_slot, 1);
    EXPECT_FALSE(defaults.options->new_game);
    EXPECT_FALSE(wind::client::has_test_start_options(*defaults.options));

    const auto result = parse({"--slot", "3", "--new-game", "--save-dir", "D:/tmp/saves", "--give", "dagger"});
    ASSERT_TRUE(result.options.has_value()) << result.error;
    EXPECT_EQ(result.options->save_slot, 3);
    EXPECT_TRUE(result.options->new_game);
    EXPECT_EQ(result.options->save_dir, std::filesystem::path("D:/tmp/saves"));
    EXPECT_TRUE(wind::client::has_test_start_options(*result.options));

    EXPECT_FALSE(parse({"--slot", "0"}).options.has_value());
    EXPECT_FALSE(parse({"--slot", "4"}).options.has_value());
}

// 타이틀 건너뛰기와 시험용 글자 입력 (17a)
TEST(ClientOptions, ParsesContinueAndTypedText) {
    const auto defaults = parse({});
    ASSERT_TRUE(defaults.options.has_value());
    EXPECT_FALSE(defaults.options->continue_game);  // 아무것도 없으면 타이틀부터

    const auto result = parse({"--continue", "--slot", "2", "--type", "바람@120", "--type", "a@b@7",
                               "--press", "backspace@130"});
    ASSERT_TRUE(result.options.has_value()) << result.error;
    EXPECT_TRUE(result.options->continue_game);
    ASSERT_EQ(result.options->typed.size(), 2u);
    EXPECT_EQ(result.options->typed[0].text, "바람");
    EXPECT_EQ(result.options->typed[0].frame, 120u);
    EXPECT_EQ(result.options->typed[1].text, "a@b");  // 마지막 @로 나눠요
    EXPECT_EQ(result.options->typed[1].frame, 7u);

    EXPECT_FALSE(parse({"--continue", "--new-game"}).options.has_value());  // 둘 다는 안 돼요
    EXPECT_FALSE(parse({"--type", "@5"}).options.has_value());             // 빈 글자
    EXPECT_FALSE(parse({"--type", "abc"}).options.has_value());            // 장 번호 없음
    EXPECT_FALSE(parse({"--type", std::string(65, 'a') + "@5"}).options.has_value());  // 너무 김
}
