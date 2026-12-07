#pragma once

// 이 파일은 무엇을 하나요?
// 플레이어 설정 한 묶음이에요. (명세 13.3, 17b)
// 화면(창 모드·배율·VSync·프레임 제한), 접근성(흔들림·번쩍임), 소리(볼륨 셋), 키 설정을 담아요.
// 값과 허용 범위만 알고, 파일(settings_file)·화면(settings_menu)·적용(앱 SettingsKeeper)은 다른 곳이 해요.
// 게임 결과(피해·이동)에는 영향을 주지 않아요. 보여 주기와 조작만 바꿔요.

#include "game/input/key_binding_set.hpp"
#include "game/presentation/feel_settings.hpp"

#include <array>
#include <cstdint>

namespace wind::game {

// 창 모드: 창 / 전체 화면(바탕화면 해상도 그대로, 테두리 없음)
enum class WindowMode : std::uint8_t { Windowed, Fullscreen };

// 고를 수 있는 프레임 제한 (0 = 제한 없음). 설정 화면은 이 순서로 넘겨요
inline constexpr std::array<int, 5> kFrameLimits{30, 60, 120, 144, 0};

struct GameSettings {
    // 범위 (설정 파일 검사와 설정 화면이 같이 써요)
    static constexpr int kMinScale = 1;
    static constexpr int kMaxScale = 12;  // 640×12 = 7680 (8K 너비)
    static constexpr int kPercentStep = 10;  // 흔들림·번쩍임·볼륨을 10%씩 바꿔요

    WindowMode window_mode = WindowMode::Windowed;
    int window_scale = 2;    // 창 크기 = 640×360 × 배율 (전체 화면이면 쓰지 않아요)
    bool vsync = true;       // 모니터 박자에 맞춰 그리기
    int frame_limit = 0;     // 초당 최대 장 수, 0 = 제한 없음 (kFrameLimits 중 하나)
    int shake_percent = 100;  // 화면 흔들림 0~100
    int flash_percent = 100;  // 번쩍임·붉은 비네트 0~100
    int master_volume = 100;  // 전체 볼륨 0~100 (소리는 오디오 단계부터)
    int music_volume = 80;    // 음악 0~100
    int effects_volume = 80;  // 효과음 0~100
    KeyBindingSet keys = KeyBindingSet::defaults();

    // 흔들림·번쩍임을 연출 세기(0~1)로
    [[nodiscard]] FeelSettings feel() const {
        return {static_cast<float>(shake_percent) / 100.0f, static_cast<float>(flash_percent) / 100.0f};
    }

    friend bool operator==(const GameSettings&, const GameSettings&) = default;
};

// 고를 수 있는 프레임 제한인가요?
[[nodiscard]] constexpr bool is_frame_limit(int fps) {
    for (const int limit : kFrameLimits) {
        if (limit == fps) return true;
    }
    return false;
}

}  // namespace wind::game
