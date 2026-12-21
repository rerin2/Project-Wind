// 이 파일은 무엇을 하나요?
// 보스 등장 장면 시간표 (설명은 boss_intro.hpp).

#include "game/presentation/boss_intro.hpp"

#include "engine/tween/easing.hpp"

#include <algorithm>

namespace wind::game {
namespace {

// start부터 length 동안 0 → 1 (그 전은 0, 그 뒤는 1). length가 0이면 바로 1
float ramp(float time, float start, float length) {
    if (length <= 0.0f) return time >= start ? 1.0f : 0.0f;
    return std::clamp((time - start) / length, 0.0f, 1.0f);
}

}  // namespace

BossIntro::BossIntro(BossIntroTuning tuning) : tuning_(tuning) {}

void BossIntro::start() {
    time_ = 0.0f;
    playing_ = true;
    roar_pending_ = false;
    roared_ = false;
    skipped_ = false;
}

void BossIntro::skip() {
    if (!playing_ || time_ >= tuning_.outro_at) return;  // 이미 돌아오는 중이면 그대로
    held_focus_ = focus_in();  // 지금 자리를 기억하고 (시간을 옮기기 전에)
    held_zoom_ = zoom_in();
    skipped_ = true;
    time_ = tuning_.outro_at;
    roared_ = true;          // 건너뛴 포효는 내지 않아요
    roar_pending_ = false;
}

void BossIntro::update(float dt_seconds) {
    if (!playing_) return;
    time_ += std::max(0.0f, dt_seconds);
    if (!roared_ && time_ >= tuning_.roar_at) {  // 포효 순간을 지났어요 (한 번만)
        roared_ = true;
        roar_pending_ = true;
    }
    if (time_ >= tuning_.total) playing_ = false;  // 끝: 모든 값이 0(줌은 1)으로 돌아와 있어요
}

bool BossIntro::take_roar() {
    const bool roar = roar_pending_;
    roar_pending_ = false;
    return roar;
}

float BossIntro::focus_in() const {
    if (skipped_) return held_focus_;
    return engine::ease(engine::Ease::InOutQuad, ramp(time_, 0.0f, tuning_.pan_in));
}

float BossIntro::zoom_in() const {
    if (skipped_) return held_zoom_;
    const float in = engine::ease(engine::Ease::OutQuad, ramp(time_, tuning_.pan_in, tuning_.zoom_in));
    return 1.0f + (tuning_.max_zoom - 1.0f) * in;
}

float BossIntro::focus() const {
    if (!playing_) return 0.0f;
    const float in = focus_in();
    const float back_start = tuning_.outro_at + tuning_.pan_out_delay;
    const float out = engine::ease(engine::Ease::InOutQuad, ramp(time_, back_start, tuning_.pan_out));
    return in * (1.0f - out);  // 들어갔다가 돌아와요
}

float BossIntro::zoom() const {
    if (!playing_) return 1.0f;
    const float out = engine::ease(engine::Ease::InOutQuad, ramp(time_, tuning_.outro_at, tuning_.zoom_out));
    return 1.0f + (zoom_in() - 1.0f) * (1.0f - out);  // 들어간 만큼에서 1배로
}

float BossIntro::letterbox() const {
    if (!playing_) return 0.0f;
    const float in = engine::ease(engine::Ease::OutQuad, ramp(time_, 0.0f, tuning_.bars_in));
    const float out = ramp(time_, tuning_.total - tuning_.bars_out, tuning_.bars_out);
    return in * (1.0f - engine::ease(engine::Ease::InQuad, out));
}

float BossIntro::title() const {
    if (!playing_ || skipped_) return 0.0f;  // 건너뛰면 자막도 안 보여요
    const float in = ramp(time_, tuning_.title_at, tuning_.title_fade);
    const float out = ramp(time_, tuning_.outro_at, tuning_.title_fade);  // 돌아오기 시작하면 사라져요
    return in * (1.0f - out);
}

float BossIntro::roar() const {
    if (!playing_) return 0.0f;
    const float rise = ramp(time_, tuning_.roar_at, tuning_.roar_rise);
    const float fall_start = tuning_.roar_at + tuning_.roar_rise + tuning_.roar_hold;
    const float fall = ramp(time_, fall_start, tuning_.roar_fall);
    return engine::ease(engine::Ease::OutQuad, rise) * (1.0f - fall);
}

}  // namespace wind::game
