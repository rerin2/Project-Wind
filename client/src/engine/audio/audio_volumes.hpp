#pragma once

// 이 파일은 무엇을 하나요?
// 볼륨 세 개(전체·음악·효과음)와 최종 소리 크기 계산이에요. (명세 5.9, 13.3, 17c)
// 설정 화면의 0~100%를 그대로 곱하면 작은 값에서 소리가 너무 크게 느껴져요(귀는 소리를 비율로 들어요).
// 그래서 슬라이더 값을 제곱해서 써요: 50% → 0.25배, 100% → 1배, 0% → 무음.

#include <algorithm>

namespace wind::engine {

// 볼륨 설정 (0~1, 설정 화면 값 ÷ 100)
struct AudioVolumes {
    float master = 1.0f;
    float music = 0.8f;
    float effects = 0.8f;
};

// 슬라이더 값(0~1) → 소리 배율 (제곱 곡선)
[[nodiscard]] inline float slider_gain(float slider) {
    const float s = std::clamp(slider, 0.0f, 1.0f);
    return s * s;
}

// 효과음 하나의 최종 크기: 전체 × 효과음 × 그 소리의 volume
[[nodiscard]] inline float effect_gain(const AudioVolumes& volumes, float sound_volume) {
    return slider_gain(volumes.master) * slider_gain(volumes.effects) * std::clamp(sound_volume, 0.0f, 1.0f);
}

// 음악 덱 하나의 최종 크기: 전체 × 음악 × 그 곡의 volume × 페이드 크기
[[nodiscard]] inline float music_gain(const AudioVolumes& volumes, float track_volume, float fade_gain) {
    return slider_gain(volumes.master) * slider_gain(volumes.music) * std::clamp(track_volume, 0.0f, 1.0f) *
           std::clamp(fade_gain, 0.0f, 1.0f);
}

}  // namespace wind::engine
