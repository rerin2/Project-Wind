// 이 파일은 무엇을 하나요?
// 볼륨 계산(제곱 곡선, 세 볼륨 곱하기)을 테스트해요. (17c)
#include "engine/audio/audio_volumes.hpp"

#include <gtest/gtest.h>

namespace {

using wind::engine::AudioVolumes;

TEST(AudioVolumes, SliderUsesASquareCurve) {
    EXPECT_FLOAT_EQ(wind::engine::slider_gain(0.0f), 0.0f);
    EXPECT_FLOAT_EQ(wind::engine::slider_gain(0.5f), 0.25f);
    EXPECT_FLOAT_EQ(wind::engine::slider_gain(1.0f), 1.0f);
    EXPECT_FLOAT_EQ(wind::engine::slider_gain(2.0f), 1.0f);   // 범위 밖은 잘라요
    EXPECT_FLOAT_EQ(wind::engine::slider_gain(-1.0f), 0.0f);
}

TEST(AudioVolumes, GainsMultiplyMasterBusAndSound) {
    const AudioVolumes v{1.0f, 0.5f, 0.5f};
    EXPECT_FLOAT_EQ(wind::engine::effect_gain(v, 0.8f), 0.25f * 0.8f);
    EXPECT_FLOAT_EQ(wind::engine::music_gain(v, 0.8f, 0.5f), 0.25f * 0.8f * 0.5f);
    const AudioVolumes muted{0.0f, 1.0f, 1.0f};  // 전체 0이면 모두 무음
    EXPECT_FLOAT_EQ(wind::engine::effect_gain(muted, 1.0f), 0.0f);
    EXPECT_FLOAT_EQ(wind::engine::music_gain(muted, 1.0f, 1.0f), 0.0f);
}

}  // namespace
