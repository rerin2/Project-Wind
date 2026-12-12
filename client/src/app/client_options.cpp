// 이 파일은 무엇을 하나요?
// 게임을 켤 때 뒤에 붙이는 말(명령줄 인자, 예: --width 1600)을 읽어서
// 실행 설정(ClientOptions)으로 바꿔 주는 곳이에요.
// 식당 주문서를 읽고 "곱빼기, 덜 맵게"를 주방 메모로 옮겨 적는 것과 비슷해요.

#include "app/client_options.hpp"

#include "app/option_values.hpp"
#include "engine/input/key_names.hpp"
#include "wind/save/save_slots.hpp"

#include "wind/cli.hpp"
#include "wind/content/content_path.hpp"

#include <cstdlib>
#include <limits>
#include <utility>

namespace wind::client {
namespace {

// 창 크기 허용 범위 (최소 320 ~ 최대 8K 너비)
constexpr std::uint64_t kMinWindowSize = 320;
constexpr std::uint64_t kMaxWindowSize = 7680;
// 성능 시험용 파티클 개수 상한 (공중 효과 통 크기와 같아요)
constexpr std::uint64_t kMaxFxStress = 4000;
// 성능 시험용 빛 개수 상한 (한 화면에 그리는 빛 최대 개수와 같아요)
constexpr std::uint64_t kMaxLightStress = 64;
// 아이템 id 길이 상한 (도감과 같아요, 14b --fill-bag)
constexpr std::size_t kMaxItemIdLength = 64;
// 저장 슬롯 수 (--slot 1~3, 16b)
constexpr std::uint64_t kSaveSlotCount = save::SaveSlots::kSlotCount;
// --give 개수 상한 (가방 24칸, 15a)
constexpr std::size_t kMaxGiveItems = 24;

// --learn 개수 상한 (마술은 다섯 개, 넉넉히, 15b)
constexpr std::size_t kMaxLearnSpells = 16;
// --type 글자 길이 상한 (이름 12글자 × 4바이트보다 넉넉히, 17a)
constexpr std::size_t kMaxTypedBytes = 64;

// --press로 누를 수 있는 키 이름인가요? 키 이름표(설정 파일과 같은 이름)에 있는 키는 모두 돼요 (17b)
bool is_scriptable_key(std::string_view name) {
    return engine::key_from_id(name).has_value();
}

// 0 이상 1 이하의 숫자 글자를 읽어요 ("0.5"). 숫자가 아니거나 범위 밖이면 nullopt
std::optional<float> parse_unit(std::string_view value) {
    const std::string text(value);
    char* end = nullptr;
    const float number = std::strtof(text.c_str(), &end);
    if (text.empty() || end != text.c_str() + text.size() || !(number >= 0.0f && number <= 1.0f)) {
        return std::nullopt;  // NaN도 여기서 걸러요 (비교가 늘 거짓)
    }
    return number;
}

// "잘못됐어요" 결과를 만들어요. 왜 잘못됐는지 메시지를 함께 담아요.
ClientParseResult fail(std::string message) {
    return ClientParseResult{.options = std::nullopt, .error = std::move(message)};
}

}  // namespace

// 인자를 앞에서부터 하나씩 읽어요. 대부분 "--이름 값" 두 개가 한 쌍이에요.
ClientParseResult parse_client_options(std::span<const std::string_view> args) {
    ClientOptions options;  // 기본값에서 시작해서, 적힌 것만 바꿔요

    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string_view arg = args[i];

        // --help는 값이 없는 유일한 옵션이라 먼저 처리해요.
        if (arg == "--help" || arg == "-h") {
            return ClientParseResult{.options = std::nullopt, .error = {}, .show_help = true};
        }
        // --new-game도 값이 없어요 (16b): 있는 저장을 무시하고 새로 시작
        if (arg == "--new-game") {
            options.new_game = true;
            continue;
        }
        // --continue도 값이 없어요 (17a): 타이틀을 건너뛰고 --slot 슬롯을 이어해요
        if (arg == "--continue") {
            options.continue_game = true;
            continue;
        }
        if (arg == "--no-audio") {  // 17c: 소리 장치를 열지 않아요
            options.no_audio = true;
            continue;
        }

        // 나머지 옵션은 모두 "--이름 값" 모양이에요. 값이 빠졌으면 오류.
        if (i + 1 >= args.size()) {
            return fail("missing value for argument: " + std::string(arg));
        }
        const std::string_view value = args[++i];  // 다음 칸이 값이에요

        if (arg == "--width" || arg == "--height") {
            const auto parsed = cli::parse_uint(value, kMinWindowSize, kMaxWindowSize);
            if (!parsed) {
                return fail(std::string(arg) + " must be an integer between " +
                            std::to_string(kMinWindowSize) + " and " +
                            std::to_string(kMaxWindowSize));
            }
            // 이름이 --width면 너비에, --height면 높이에 저장해요.
            (arg == "--width" ? options.window_width : options.window_height) =
                static_cast<std::uint32_t>(*parsed);
        } 
        else if (arg == "--max-frames") {
            // 0장은 의미가 없으니 1장 이상만 받아요.
            const auto parsed =
                cli::parse_uint(value, 1, std::numeric_limits<std::uint64_t>::max());
            if (!parsed) {
                return fail("--max-frames must be a positive integer");
            }
            options.max_frames = *parsed;
        }
         else if (arg == "--content-dir") {
            // 게임 자료 폴더 위치를 바꿔요.
            options.content_dir = std::filesystem::path(value);
        } 
        else if (arg == "--map") {
            // 맵 위치도 자료 폴더 밖을 가리키지 못하게 문지기 검사를 해요.
            auto normalized = content::normalize_content_path(value);
            if (!normalized) {
                return fail("--map must be a relative path inside the content folder");
            }
            options.map = std::move(*normalized);
        } 
        else if (arg == "--screenshot-at") {
            const auto parsed =
                cli::parse_uint(value, 1, std::numeric_limits<std::uint64_t>::max());
            if (!parsed) {
                return fail("--screenshot-at must be a positive integer");
            }
            options.screenshot_at.push_back(*parsed);
        }
        else if (arg == "--screenshot-dir") {
            options.screenshot_dir = std::filesystem::path(value);
        }
        else if (arg == "--save-dir") {
            options.save_dir = std::filesystem::path(value);  // 시험 실행은 스크래치 폴더에 (16b)
        }
        else if (arg == "--settings-dir") {
            options.settings_dir = std::filesystem::path(value);  // 시험 실행은 스크래치 폴더에 (17b)
        }
        else if (arg == "--slot") {
            const auto parsed = cli::parse_uint(value, 1, kSaveSlotCount);
            if (!parsed) return fail("--slot must be 1-" + std::to_string(kSaveSlotCount));
            options.save_slot = static_cast<int>(*parsed);
        }
        else if (arg == "--fx-stress") {
            // 성능 시험용: 파티클을 몇 개쯤 띄울지 (0~4000)
            const auto parsed = cli::parse_uint(value, 0, kMaxFxStress);
            if (!parsed) {
                return fail("--fx-stress must be an integer between 0 and " +
                            std::to_string(kMaxFxStress));
            }
            options.fx_stress = static_cast<std::uint32_t>(*parsed);
        }
        else if (arg == "--auto-move") {
            // 시험용: up / down / left / right 중 하나를 계속 누르고 있어요.
            const auto dir = world::parse_direction(value);
            if (!dir) {
                return fail("--auto-move must be one of up|down|left|right");
            }
            options.auto_move = *dir;
        }
        else if (arg == "--press") {
            // 시험용 키 누르기: "키이름@장번호" (예: f6@60)
            const auto at = value.find('@');
            const auto frame = at == std::string_view::npos
                                   ? std::nullopt
                                   : cli::parse_uint(value.substr(at + 1), 1,
                                                     std::numeric_limits<std::uint64_t>::max());
            const std::string_view key = at == std::string_view::npos ? value : value.substr(0, at);
            if (!frame || !is_scriptable_key(key)) {
                return fail("--press must look like f6@60 (keys: a-z 0-9 up down left right space shift ctrl alt tab enter esc backspace f3-f7 f12)");
            }
            options.presses.push_back({std::string(key), *frame});
        }
        else if (arg == "--type") {
            // 시험용 글자 입력: "글자@장번호" (예: 바람@120). 글자에 @가 들어갈 수 있어 마지막 @로 나눠요 (17a)
            const auto at = value.rfind('@');
            const auto frame = at == std::string_view::npos
                                   ? std::nullopt
                                   : cli::parse_uint(value.substr(at + 1), 1,
                                                     std::numeric_limits<std::uint64_t>::max());
            const std::string_view text = at == std::string_view::npos ? value : value.substr(0, at);
            if (!frame || text.empty() || text.size() > kMaxTypedBytes) {
                return fail("--type must look like text@120 (1-" + std::to_string(kMaxTypedBytes) + " bytes of text)");
            }
            options.typed.push_back({std::string(text), *frame});
        }
        else if (arg == "--hold") {
            // 시험용 키 누르고 있기: "키이름@시작장-끝장" (예: shift@30-200)
            const auto at = value.find('@');
            const auto dash = at == std::string_view::npos ? std::string_view::npos : value.find('-', at);
            const auto max = std::numeric_limits<std::uint64_t>::max();
            const auto from = dash == std::string_view::npos
                                  ? std::nullopt
                                  : cli::parse_uint(value.substr(at + 1, dash - at - 1), 1, max);
            const auto to = dash == std::string_view::npos
                                ? std::nullopt
                                : cli::parse_uint(value.substr(dash + 1), 1, max);
            const std::string_view key = at == std::string_view::npos ? value : value.substr(0, at);
            if (!from || !to || *to < *from || !is_scriptable_key(key)) {
                return fail("--hold must look like shift@30-200 (same keys as --press, start <= end)");
            }
            options.holds.push_back({std::string(key), *from, *to});
        }
        else if (arg == "--time") {
            // 시작 시각: 0 이상 24 미만의 숫자 (18.5 = 오후 6시 30분)
            const std::string text(value);
            char* end = nullptr;
            const float hour = std::strtof(text.c_str(), &end);
            if (text.empty() || end != text.c_str() + text.size() || !(hour >= 0.0f && hour < 24.0f)) {
                return fail("--time must be a number of hours from 0 to below 24 (e.g. 18.5)");
            }
            options.start_hour = hour;
        }
        else if (arg == "--runes") {
            // 시험용 시작 룬 (13c 레벨업 화면 확인용): 0 ~ 999,999,999 정수
            const std::string text(value);
            char* end = nullptr;
            const long long runes = std::strtoll(text.c_str(), &end, 10);
            if (text.empty() || end != text.c_str() + text.size() || runes < 0 || runes > 999'999'999LL) {
                return fail("--runes must be an integer from 0 to 999999999");
            }
            options.start_runes = runes;
        }
        else if (arg == "--fill-bag") {
            // 시험용 (14b): 가방 모든 칸을 이 아이템으로 채운 채 시작해요 ("가득 찼다" 확인용).
            // 도감에 있는지는 도감을 읽은 뒤에 확인해요 (없으면 경고하고 빈 가방)
            if (value.empty() || value.size() > kMaxItemIdLength) return fail("--fill-bag needs an item id");
            options.fill_bag_item = std::string(value);
        }
        else if (arg == "--give") {
            // 시험용 (15a): 이 아이템을 하나 가방에 넣고 시작해요 (여러 번 쓸 수 있어요, 가방 칸 수까지)
            if (value.empty() || value.size() > kMaxItemIdLength) return fail("--give needs an item id");
            if (options.give_items.size() >= kMaxGiveItems) return fail("too many --give options");
            options.give_items.emplace_back(value);
        }
        else if (arg == "--learn") {
            // 시험용 (15b): 이 마술(spells/<id>.json)을 배우고, 지능이 되면 빈 마술 칸에 넣어요 (여러 번)
            if (!is_simple_id(value)) return fail("--learn needs a spell id (a-z, 0-9, _)");
            if (options.learn_spells.size() >= kMaxLearnSpells) return fail("too many --learn options");
            options.learn_spells.emplace_back(value);
        }
        else if (arg == "--stat") {
            // 시험용 (15b): 시작 능력치 하나를 정해요. 예: --stat intelligence=20 (1~60)
            if (!parse_stat(value, options.start_stats)) {
                return fail("--stat needs name=value, name: vigor|mind|endurance|strength|intelligence, value 1-60");
            }
        }
        else if (arg == "--shake" || arg == "--flash") {
            // 접근성: 화면 흔들림 / 맞을 때 번쩍임 세기 0~1 (0이면 끔)
            const auto strength = parse_unit(value);
            if (!strength) {
                return fail(std::string(arg) + " must be a number from 0 to 1 (0 turns it off)");
            }
            (arg == "--shake" ? options.shake : options.flash) = *strength;  // 이번 실행만 (17b)
        }
        else if (arg == "--weather") {
            // 처음 날씨 이름. 맵의 날씨 표에 없는 이름이면 확률대로 골라요.
            if (value.empty() || value.size() > 32) {
                return fail("--weather must be a weather id of 1-32 characters");
            }
            options.start_weather = std::string(value);
        }
        else if (arg == "--light-stress") {
            // 성능 시험용: 빛을 몇 개 더 놓을지 (0~64)
            const auto parsed = cli::parse_uint(value, 0, kMaxLightStress);
            if (!parsed) {
                return fail("--light-stress must be an integer between 0 and " +
                            std::to_string(kMaxLightStress));
            }
            options.light_stress = static_cast<std::uint32_t>(*parsed);
        }
        else if (arg == "--log-level") {
            const auto parsed = log::parse_level(value);
            if (!parsed) {
                return fail("--log-level must be one of trace|debug|info|warn|error|critical|off");
            }
            options.log_level = *parsed;
        } 
        else {
            // 모르는 인자는 못 본 척하지 않고 거절해요. (오타를 빨리 알아채려고)
            return fail("unknown argument: " + std::string(arg));
        }
    }
    // 바로 새 게임과 바로 이어하기는 함께 쓸 수 없어요 (17a)
    if (options.new_game && options.continue_game) return fail("use only one of --new-game and --continue");

    return ClientParseResult{.options = options};
}

bool has_test_start_options(const ClientOptions& options) {
    return options.start_runes > 0 || options.start_stats != progression::Stats{} || !options.learn_spells.empty() ||
           !options.fill_bag_item.empty() || !options.give_items.empty();
}

// --help를 입력하면 보여 주는 사용 설명서 (영어)
std::string_view client_usage() {
    return "Usage: wind_client [options]\n"
           "  --width <px>         window width for this run, 320-7680 (default: settings)\n"
           "  --height <px>        window height for this run, 320-7680 (default: settings)\n"
           "                       (either one opens a window of that size and ignores the saved\n"
           "                       window mode and scale for this run; the settings file is not changed)\n"
           "  --settings-dir <dir> settings.json folder (default %APPDATA%\\ProjectWIND)\n"
           "  --max-frames <n>     close after n frames (for smoke tests)\n"
           "  --content-dir <dir>  content root folder (default: repository content/)\n"
           "  --map <path>         map to enter, relative to the content root\n"
           "                       (default maps/test_meadow.json)\n"
           "  --log-level <level>  trace|debug|info|warn|error|critical|off (default info)\n"
           "  --screenshot-at <n>  save a screenshot after frame n; may repeat (for checks)\n"
           "  --screenshot-dir <dir>\n"
           "                       screenshot folder (default %APPDATA%\\ProjectWIND\\screenshots)\n"
           "  --slot <1-3>         save slot (default 1)\n"
           "  --save-dir <dir>     save folder (default %APPDATA%\\ProjectWIND\\saves)\n"
           "  --new-game           ignore the slot's save and start a new game\n"
           "                       (test-only options apply only to a new game)\n"
           "  --continue           skip the title and continue the --slot save\n"
           "                       (without --new-game or --continue the game opens on the title)\n"
           "  --no-audio           do not open the sound device (quiet test runs)\n"
           "  --fx-stress <n>      keep about n extra particles on screen, 0-4000 (perf check)\n"
           "  --light-stress <n>   add n lights around the start, 0-64; needs a lit map (perf check)\n"
           "  --auto-move <dir>    hold up|down|left|right for the whole run (for checks)\n"
           "  --press <key@frame>  tap a key at a frame, e.g. f6@60; may repeat (for checks)\n"
           "  --hold <key@a-b>     hold a key from frame a to b, e.g. shift@30-200; may repeat\n"
           "  --type <text@frame>  type text at a frame (name entry check), e.g. wind@120; may repeat\n"
           "  --time <hours>       start time of day, 0 to below 24 (default 9)\n"
           "  --runes <n>          test only: start with n runes (0-999999999, default 0)\n"
           "  --fill-bag <item>    test only: start with every bag slot full of this item\n"
           "  --give <item>        test only: put one of this item in the bag (repeatable)\n"
           "  --learn <spell>      test only: learn a spell and put it in a free slot (repeatable)\n"
           "  --stat <name>=<n>    test only: start with this stat (e.g. intelligence=20, 1-60)\n"
           "  --weather <id>       start weather from the map's table, e.g. rain\n"
           "  --shake <0-1>        screen shake strength for this run (default: settings, 0 = off)\n"
           "  --flash <0-1>        hit flash strength for this run (default: settings, 0 = off)\n"
           "  --help               show this message\n";
}

}  // namespace wind::client
