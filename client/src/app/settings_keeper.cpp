// 이 파일은 무엇을 하나요?
// 설정 담당: settings.json 읽기, 실행 옵션과 합치기, 화면·키·볼륨에 적용하기, 파일에 쓰기. (17b, 볼륨 17c)

#include "app/settings_keeper.hpp"

#include "app/client_options.hpp"
#include "engine/audio/sdl_audio.hpp"
#include "engine/platform/frame_pacer.hpp"
#include "engine/platform/sdl_platform.hpp"
#include "game/input/input_bindings.hpp"
#include "game/input/key_binding_set.hpp"
#include "game/settings/settings_file.hpp"

#include "wind/log.hpp"

#include <string>

namespace wind::client {
namespace {

constexpr std::uint32_t kLogicalWidth = 640;  // 게임 화면 기본 크기 (창 배율 1)
constexpr std::uint32_t kLogicalHeight = 360;

// 설정 파일 위치 (옵션 폴더 > 사용자 폴더). 사용자 폴더를 모르면 빈 경로
std::filesystem::path settings_file(const ClientOptions& options) {
    if (!options.settings_dir.empty()) return options.settings_dir / "settings.json";
    const auto user_dir = engine::SdlPlatform::user_data_dir();
    return user_dir.empty() ? std::filesystem::path() : user_dir / "settings.json";
}

// 실행 옵션 창 크기: 하나만 주면 다른 쪽을 16:9로 맞춰요
std::optional<WindowSize> window_override(const ClientOptions& options) {
    if (!options.window_width && !options.window_height) return std::nullopt;
    // value_or(...)는 괄호 안을 항상 계산하니, 빈 쪽을 읽지 않게 if로 나눠요
    WindowSize size;
    if (options.window_width) {
        size.width = *options.window_width;
    } else {
        size.width = *options.window_height * kLogicalWidth / kLogicalHeight;
    }
    if (options.window_height) {
        size.height = *options.window_height;
    } else {
        size.height = *options.window_width * kLogicalHeight / kLogicalWidth;
    }
    return size;
}

const char* status_name(game::SettingsLoad::Status status) {
    switch (status) {
        case game::SettingsLoad::Status::Missing: return "not found, using defaults";
        case game::SettingsLoad::Status::Ok: return "loaded";
        case game::SettingsLoad::Status::Repaired: return "loaded, bad entries reset to defaults";
        case game::SettingsLoad::Status::Unreadable: return "unreadable, using defaults";
    }
    return "?";
}

}  // namespace

SettingsKeeper::SettingsKeeper(const ClientOptions& options)
    : file_(settings_file(options)),
      window_override_(window_override(options)),
      shake_override_(options.shake),
      flash_override_(options.flash) {
    if (file_.empty()) {
        log::warn("Settings: no user folder, using defaults (changes will not be saved)");
        return;
    }
    auto loaded = game::load_settings(file_);
    log::info("Settings {}: {}", file_.string(), status_name(loaded.status));
    for (const auto& problem : loaded.problems) log::warn("Settings: {}", problem);  // 틀린 칸마다 한 줄
    settings_ = std::move(loaded.settings);
}

WindowSize SettingsKeeper::first_window_size() const {
    if (window_override_) return *window_override_;
    const auto scale = static_cast<std::uint32_t>(settings_.window_scale);
    return {kLogicalWidth * scale, kLogicalHeight * scale};
}

void SettingsKeeper::apply_startup(const SettingsTargets& targets) {
    if (window_override_) {
        log::info("Window size {}x{} from the command line (settings window mode ignored for this run)",
                  window_override_->width, window_override_->height);
    }
    apply_now(targets, !window_override_);  // 옵션 크기가 있으면 창은 그대로
}

bool SettingsKeeper::apply(const game::GameSettings& settings, const SettingsTargets& targets) {
    settings_ = settings;
    // 플레이어가 직접 고른 설정이 이제부터 이겨요 (실행 옵션은 시작에만)
    window_override_.reset();
    shake_override_.reset();
    flash_override_.reset();
    apply_now(targets, true);
    ++applied_count_;
    if (file_.empty()) return false;
    std::string error;
    if (!game::save_settings(file_, settings_, error)) {
        log::error("Settings not saved to {}: {}", file_.string(), error);
        return false;
    }
    log::info("Settings saved to {}", file_.string());
    return true;
}

game::FeelSettings SettingsKeeper::feel() const {
    game::FeelSettings feel = settings_.feel();
    if (shake_override_) feel.shake = *shake_override_;
    if (flash_override_) feel.flash = *flash_override_;
    return feel;
}

void SettingsKeeper::apply_now(const SettingsTargets& targets, bool window) {
    if (window) {
        (void)targets.platform.set_display(settings_.window_mode == game::WindowMode::Fullscreen,
                                           settings_.window_scale);
    }
    (void)targets.platform.set_vsync(settings_.vsync);  // 실패해도 이유는 로그에 있고 게임은 계속돼요
    targets.pacer.set_limit(settings_.frame_limit);
    targets.bindings = game::make_bindings(settings_.keys);
    // 볼륨: 설정 화면의 0~100% → 0~1 (소리 크기 곡선은 오디오 쪽이 정해요)
    targets.audio.set_volumes({static_cast<float>(settings_.master_volume) / 100.0f,
                               static_cast<float>(settings_.music_volume) / 100.0f,
                               static_cast<float>(settings_.effects_volume) / 100.0f});
    log::info("Settings applied: vsync {}, frame limit {}, shake {}%, flash {}%, volume {}/{}/{}%",
              settings_.vsync ? "on" : "off", settings_.frame_limit, settings_.shake_percent, settings_.flash_percent,
              settings_.master_volume, settings_.music_volume, settings_.effects_volume);
}

}  // namespace wind::client
