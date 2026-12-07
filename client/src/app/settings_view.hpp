#pragma once

// 이 파일은 무엇을 하나요?
// 설정 화면 그리기예요. (17b) 값은 game::SettingsMenu에서 읽기만 해요.
// - 첫 화면: 줄마다 이름(왼쪽)과 값(오른쪽). 고른 줄은 금빛 바탕과 ◀ 값 ▶, 적용 안 한 값은 금빛 점.
// - 키 설정 표: 동작 16줄 × 키 3칸. 고른 칸은 금빛 테두리, 기다리는 칸은 깜빡이는 "키 입력…".
// - "버릴까요?" 확인 창, "적용했어요"·"맞바꿨어요" 짧은 알림, 거절되면 표가 흔들려요.
// 수치의 이유는 docs/VISUALS.md "Settings screen" 절에 있어요.

#include "engine/core/math.hpp"

namespace wind::engine {
class UiPainter;
}

namespace wind::game {
class SettingsMenu;
}

namespace wind::client {

class SettingsView {
public:
    // 화면이 열릴 때: 나타나기 트윈을 처음부터
    void reset(const game::SettingsMenu& menu);
    // 시계: 나타나기, 알림, 흔들림, 커서 깜빡임
    void update(float dt_seconds, const game::SettingsMenu& menu);
    void draw(engine::UiPainter& painter, engine::Vec2 screen, const game::SettingsMenu& menu) const;

private:
    void draw_main(engine::UiPainter& painter, engine::RectF panel, const game::SettingsMenu& menu) const;
    void draw_keys(engine::UiPainter& painter, engine::RectF panel, const game::SettingsMenu& menu) const;
    void draw_confirm(engine::UiPainter& painter, engine::Vec2 screen) const;
    // 아래 알림 한 줄 ("적용했어요" 등), 남은 시간에 따라 흐려져요
    void draw_toast(engine::UiPainter& painter, engine::RectF panel) const;

    float seconds_ = 0.0f;       // 열린 뒤 흐른 시간 (나타나기·깜빡임)
    float toast_left_ = 0.0f;    // 알림이 남은 시간
    bool toast_swap_ = false;    // 알림 종류: 맞바꿈(true) / 적용(false)
    float shake_left_ = 0.0f;    // 거절 흔들림 남은 시간
    int seen_applied_ = 0;       // 마지막으로 본 적용 횟수
    int seen_swapped_ = 0;       // 마지막으로 본 맞바꿈 횟수
    int seen_refused_ = 0;       // 마지막으로 본 거절 횟수
};

}  // namespace wind::client
