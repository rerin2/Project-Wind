#pragma once

// 이 파일은 무엇을 하나요?
// 앱의 "설정 담당"이에요. (명세 12.1, 13.3, 17b)
// - 켤 때 settings.json을 읽어요(없거나 틀려도 기본값으로 계속, 이유는 로그에).
// - 화면(창 모드·배율·VSync)·프레임 제한·키·흔들림/번쩍임을 실제로 적용해요.
// - 실행 옵션(--width/--height, --shake/--flash)은 이번 실행의 시작만 이겨요(파일은 안 바꿈, 개발자와 정함).
//   설정 화면에서 "적용"을 누르면 그때부터는 화면에 보이는 설정을 따르고 파일에 써요.
// 설정 파일 위치: --settings-dir 폴더, 없으면 %APPDATA%\ProjectWIND\settings.json

#include "game/presentation/feel_settings.hpp"
#include "game/settings/game_settings.hpp"

#include <cstdint>
#include <filesystem>
#include <optional>

namespace wind::engine {
class SdlPlatform;
class FramePacer;
}  // namespace wind::engine

namespace wind::game {
class InputBindings;
}

namespace wind::client {

struct ClientOptions;

// 창을 만들 때 쓸 크기
struct WindowSize {
    std::uint32_t width = 1280;
    std::uint32_t height = 720;
};

class SettingsKeeper {
public:
    // 설정 파일을 읽어요 (어떤 파일이어도 멈추지 않아요)
    explicit SettingsKeeper(const ClientOptions& options);

    // 창을 처음 만들 크기: 실행 옵션 크기, 아니면 640×360 × 배율
    [[nodiscard]] WindowSize first_window_size() const;
    // 켤 때 한 번: 창 모드(옵션 크기가 없을 때만)·VSync·프레임 제한·키를 적용해요
    void apply_startup(engine::SdlPlatform& platform, engine::FramePacer& pacer, game::InputBindings& bindings);
    // 설정 화면의 "적용": 모두 적용하고 파일에 써요. 파일 쓰기가 실패하면 false (적용은 이미 됐어요)
    bool apply(const game::GameSettings& settings, engine::SdlPlatform& platform, engine::FramePacer& pacer,
               game::InputBindings& bindings);

    // 지금 설정 (파일에서 읽었거나 마지막으로 적용한 것)
    [[nodiscard]] const game::GameSettings& settings() const { return settings_; }
    // 지금 흔들림·번쩍임 세기 (실행 옵션이 있으면 그 값, 적용 뒤에는 설정 값)
    [[nodiscard]] game::FeelSettings feel() const;
    // 적용 횟수 (필드가 늘어난 것을 보고 흔들림·번쩍임을 다시 받아요)
    [[nodiscard]] int applied_count() const { return applied_count_; }
    [[nodiscard]] const std::filesystem::path& file() const { return file_; }

private:
    // 화면·VSync·프레임 제한·키 (window: 창 모드도 바꿀지)
    void apply_now(engine::SdlPlatform& platform, engine::FramePacer& pacer, game::InputBindings& bindings,
                   bool window);

    std::filesystem::path file_;  // 비면 저장하지 않아요 (사용자 폴더를 모를 때)
    game::GameSettings settings_;
    std::optional<WindowSize> window_override_;  // --width/--height
    std::optional<float> shake_override_;        // --shake
    std::optional<float> flash_override_;        // --flash
    int applied_count_ = 0;
};

}  // namespace wind::client
