#pragma once

// 이 파일은 무엇을 하나요?
// 게임을 켤 때 고를 수 있는 설정(창 크기, 맵 파일 등)을 담는 "주문서"의 모양을 정해요.
// SDL(창 도구 상자)을 쓰지 않아서, 창을 띄우지 않고도 숙제 검사(테스트)를 할 수 있어요.


#include "wind/log.hpp"
#include "wind/progression/stats.hpp"
#include "wind/world/direction.hpp"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace wind::client {

// 실행 설정. 아무것도 안 적어도 기본값으로 잘 실행돼요.
struct ClientOptions {
    // 창 크기(픽셀). 하나라도 주면 이번 실행만 그 크기의 창으로 열어요(설정의 창 모드·배율보다 이김, 17b).
    // 하나만 주면 다른 쪽은 16:9로 맞춰요. 비면 설정 파일대로
    std::optional<std::uint32_t> window_width;
    std::optional<std::uint32_t> window_height;
    // 이 장수만큼 그리면 창을 저절로 닫아요. (자동 시험용) 비어 있으면 사용자가 닫을 때까지 실행.
    std::optional<std::uint64_t> max_frames;
    log::Level log_level = log::Level::Info;  // 기록(로그)을 얼마나 자세히 남길지
    // 게임 자료(콘텐츠) 폴더. 기본값은 빌드할 때의 저장소 content 폴더예요.
    std::filesystem::path content_dir = WIND_DEFAULT_CONTENT_DIR;
    // 처음 들어갈 맵 (콘텐츠 폴더 기준 위치)
    std::string map = "maps/village.json";  // 새 게임은 마을에서 시작해요 (18a)
    // 이 장(프레임) 번호들을 그린 뒤 스크린샷을 저장해요. (자동 시험용, 키를 누르지 않아도 돼요)
    // --screenshot-at을 여러 번 쓰면 여러 장을 찍어요.
    std::vector<std::uint64_t> screenshot_at;
    // 성능 시험: 화면에 약 이만큼의 파티클을 계속 띄워요 (0이면 끔, 최대 4000).
    std::uint32_t fx_stress = 0;
    // 성능 시험: 시작 위치 주변에 빛을 이만큼 더 놓아요 (0이면 끔, 최대 64).
    std::uint32_t light_stress = 0;
    // 시험용: 이 방향키를 처음부터 끝까지 누르고 있는 것처럼 해요 (화면 확인 자동화).
    std::optional<world::Direction> auto_move;
    // 시험용: 정해진 장(프레임)에서 키를 한 번 눌렀다 떼요. 예: --press f6@60 (여러 번 쓸 수 있어요)
    struct KeyPress {
        std::string key;       // 키 이름: f3 f4 f5 f6 f12 space up down left right
        std::uint64_t frame = 0;
    };
    std::vector<KeyPress> presses;
    // 시험용: from번째 장부터 to번째 장까지 키를 누르고 있어요. 예: --hold shift@30-200
    struct KeyHold {
        std::string key;
        std::uint64_t from = 0;
        std::uint64_t to = 0;
    };
    std::vector<KeyHold> holds;
    // 시험용: 정해진 장에서 글자를 입력해요 (이름 입력 화면 확인, 17a). 예: --type 바람@120
    struct TypedText {
        std::string text;  // UTF-8, 1~64바이트
        std::uint64_t frame = 0;
    };
    std::vector<TypedText> typed;
    // 시작 시각 (0~24). 비어 있으면 아침 9시.
    std::optional<float> start_hour;
    std::int64_t start_runes = 0;  // 시험용 시작 룬 (--runes, 13c)
    progression::Stats start_stats;  // 시험용 시작 능력치 (--stat intelligence=20, 15b). 기본 모두 10
    std::vector<std::string> learn_spells;  // 시험용: 배우고 빈 칸에 넣을 마술 id (--learn, 여러 번, 15b)
    std::string fill_bag_item;     // 시험용: 가방 모든 칸을 이 아이템으로 채워요 (--fill-bag, 14b). 비면 빈 가방
    std::vector<std::string> give_items;  // 시험용: 가방에 하나씩 넣을 아이템들 (--give, 여러 번, 15a)
    // 접근성: 화면 흔들림·번쩍임 세기 0~1 (--shake, --flash). 주면 이번 실행만 설정보다 이겨요 (17b)
    std::optional<float> shake;
    std::optional<float> flash;
    // 처음 날씨 이름 ("rain" 등). 비어 있으면 날씨 표의 확률대로.
    std::string start_weather;
    // 스크린샷 저장 폴더. 비어 있으면 %APPDATA%\ProjectWIND\screenshots
    std::filesystem::path screenshot_dir;
    // 저장 (16b): 슬롯 1~3, 저장 폴더(비면 %APPDATA%\ProjectWIND\saves), 있는 저장 무시하고 새로 시작.
    // 시험용 옵션(--stat·--give·--learn·--runes·--fill-bag)은 새 게임에서만 써요.
    int save_slot = 1;
    std::filesystem::path save_dir;
    // 설정 파일 폴더 (17b). 비면 %APPDATA%\ProjectWIND (settings.json)
    std::filesystem::path settings_dir;
    bool new_game = false;
    // 타이틀 건너뛰기 (17a, 개발자와 정함): --new-game은 바로 새 게임, --continue는 바로 이어하기 (--slot 슬롯).
    // 둘 다 없으면 타이틀부터 시작해요
    bool continue_game = false;
    // 소리 끄기 (17c): 소리 장치를 열지 않아요 (시험 실행이 시끄럽지 않게)
    bool no_audio = false;
};

// 시험용 시작 옵션이 하나라도 있나요? (저장을 불러오면 무시하고 경고해요, 16b)
[[nodiscard]] bool has_test_start_options(const ClientOptions& options);

// 주문서를 읽은 결과. 셋 중 하나예요: 성공 / 실패 / 도움말 보여 주기
struct ClientParseResult {
    std::optional<ClientOptions> options;  // 성공하면 여기에 설정이 들어 있어요
    std::string error;                     // 실패하면 사람이 읽을 이유가 들어 있어요
    bool show_help = false;                // --help를 입력했으면 true
};

// 명령줄 인자(켤 때 뒤에 붙인 말)를 읽어요. 프로그램 이름(argv[0])은 빼고 넘겨 줘야 해요.
[[nodiscard]] ClientParseResult parse_client_options(std::span<const std::string_view> args);

// --help나 오류 때 보여 줄 사용 설명서
[[nodiscard]] std::string_view client_usage();

}  // namespace wind::client
