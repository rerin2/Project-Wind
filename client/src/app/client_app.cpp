// 이 파일은 무엇을 하나요?
// 게임 클라이언트의 맨 위예요. 게임을 켜서 끌 때까지 하나씩인 준비물(창, 그림 관리자, UI 화가)을 만들고,
// 타이틀 화면과 한 판의 게임(필드)을 번갈아 돌려요. (17a부터)
//   타이틀 → (새 게임 / 이어하기) → 필드 → ("타이틀로") → 타이틀 → ...
// 실행 옵션 --new-game·--continue가 있으면 처음 한 번은 타이틀을 건너뛰어요 (화면 확인 스크립트용).

#include "app/client_app.hpp"

#include "app/app_context.hpp"
#include "app/field_play.hpp"
#include "app/frame_shots.hpp"
#include "app/settings_keeper.hpp"
#include "app/title_scene.hpp"
#include "app/ui_resources.hpp"
#include "engine/audio/sdl_audio.hpp"
#include "engine/audio/sound_catalog_loader.hpp"
#include "engine/platform/frame_pacer.hpp"
#include "engine/platform/sdl_platform.hpp"
#include "engine/resources/resource_manager.hpp"
#include "engine/ui/ui_painter.hpp"
#include "game/input/input_bindings.hpp"

#include "wind/log.hpp"
#include "wind/version.hpp"

#include <optional>
#include <string>

namespace wind::client {
namespace {

// 게임 화면의 기본 크기(논리 해상도) 640x360. 32픽셀 칸이 가로 20칸, 세로 약 11칸 보여요.
// 창이 크면 2배, 3배처럼 딱 떨어지는 배수로 키워서 도트 그림이 흐려지지 않아요.
constexpr std::int32_t kLogicalWidth = 640;
constexpr std::int32_t kLogicalHeight = 360;
// UI 테마 파일 (창 테두리, 글꼴, 글자 색)
constexpr std::string_view kUiTheme = "ui/theme.json";
// 소리 목록 파일 (17c)
constexpr std::string_view kSoundCatalog = "audio/sounds.json";

// 소리 장치를 열어요. --no-audio이거나, 목록이 틀리거나, 장치가 없으면 소리 없이 계속 (명세 5.9)
void open_audio(engine::SdlAudio& audio, const ClientOptions& options) {
    if (options.no_audio) {
        log::info("Audio off (--no-audio)");
        return;
    }
    auto catalog = engine::load_sound_catalog_file(options.content_dir, kSoundCatalog);
    if (!catalog.ok()) {
        for (const auto& error : catalog.errors) {
            log::warn("Audio: {} {}: {}", error.file, error.field, error.message);
        }
        log::warn("Audio off: the sound list could not be read");
        return;
    }
    (void)audio.open(options.content_dir, std::move(*catalog.value));  // 못 열면 이유는 로그에
}

// 처음 한 번: 실행 옵션이 타이틀을 건너뛰라고 하면 그 요청 (없으면 타이틀부터)
std::optional<PlayRequest> skip_title_request(const ClientOptions& options) {
    if (options.new_game) return PlayRequest{true, options.save_slot, {}};
    if (options.continue_game) return PlayRequest{false, options.save_slot, {}};
    return std::nullopt;
}

}  // namespace

ClientApp::ClientApp(ClientOptions options) : options_(std::move(options)) {}

int ClientApp::run() {
    log::info("{} client {} starting", kGameName, kVersion);
    log::info("Content folder: {}", options_.content_dir.string());

    // 준비물을 만드는 순서가 중요해요. C++에서는 나중에 만든 것이 먼저 정리돼요.
    // 그래서 (한 판의 필드) → 그림 관리자 → 창·렌더러 순서로 안전하게 치워져요.
    // 설정 파일을 창보다 먼저 읽어요: 창 크기를 설정의 배율로 만들 수 있게 (17b)
    SettingsKeeper settings(options_);
    const WindowSize window = settings.first_window_size();
    auto platform = engine::SdlPlatform::create({
        .title = std::string(kGameName),
        .width = window.width,
        .height = window.height,
        .logical_width = kLogicalWidth,
        .logical_height = kLogicalHeight,
    });
    if (!platform) {
        log::critical("Client failed to initialize the platform layer");
        return 1;  // 창을 못 만들면 게임을 할 수 없어요
    }
    engine::FramePacer pacer;                                     // 프레임 제한 (17b)
    game::InputBindings bindings = game::InputBindings::defaults();  // 키 버튼표 (아래에서 설정대로 채워요)
    engine::SdlAudio audio;  // 소리 (17c): 창(SDL)보다 나중에 만들어서 먼저 정리돼요
    open_audio(audio, options_);
    settings.apply_startup({*platform, pacer, bindings, audio});  // 창 모드·VSync·프레임 제한·키·볼륨
    engine::ResourceManager resources(platform->renderer(), options_.content_dir);  // 그림 파일 보관 담당
    // UI 준비물: 테마·글꼴·테두리 그림. 화가(painter)는 이걸 빌려 쓰니까 먼저 만들어요.
    const UiResources ui_resources = load_ui_resources(resources, platform->text(), kUiTheme);
    engine::UiPainter painter(platform->renderer(), platform->text(), ui_resources.theme, ui_resources.frames);
    FrameShots shots(options_);  // F12·--screenshot-at 사진
    AppContext app{options_, *platform, resources, painter, bindings, settings, pacer, audio, shots, frames_rendered_};

    int exit_code = 0;
    std::optional<PlayRequest> request = skip_title_request(options_);
    while (true) {
        // 1) 타이틀 (건너뛰기 요청이 없을 때)
        if (!request) {
            const auto choice = TitleScene(app).run();
            if (choice.kind == game::TitleChoice::Kind::Quit) break;
            request = PlayRequest{choice.kind == game::TitleChoice::Kind::NewGame, choice.slot, choice.hero_name};
        }
        // 2) 한 판
        const PlayEnd end = FieldPlay(app).run(*request);
        request.reset();
        if (end == PlayEnd::Failed) exit_code = 1;  // 규칙 파일·맵이 틀려요 (이유는 로그에)
        if (end != PlayEnd::ToTitle) break;
        log::info("Back to the title");
    }

    log::info("Client stopped cleanly after {} frames", frames_rendered_);
    return exit_code;
}

}  // namespace wind::client
