// 이 파일은 무엇을 하나요?
// 효과음 칸 고르기(VoicePool) 규칙을 테스트해요. (17c)
// 빈 칸 쓰기, 같은 소리 동시 재생 제한, 칸이 꽉 차면 가장 오래된 소리 끊기, 음높이 폭, 끝난 칸 비우기.
#include "engine/audio/voice_pool.hpp"

#include <gtest/gtest.h>

namespace {

using wind::engine::VoicePool;

TEST(VoicePool, UsesFreeVoicesInOrder) {
    VoicePool pool(4, 1);
    EXPECT_EQ(pool.pick(0, 1.0f, 4, 0.0f).voice, 0u);
    EXPECT_EQ(pool.pick(1, 1.0f, 4, 0.0f).voice, 1u);
    const auto third = pool.pick(2, 1.0f, 4, 0.0f);
    EXPECT_EQ(third.voice, 2u);
    EXPECT_FALSE(third.stole);
    EXPECT_FLOAT_EQ(third.pitch, 1.0f);  // 폭 0 = 원래 음높이
    EXPECT_EQ(pool.busy_count(), 3u);
}

// 같은 소리가 max_voices개면 그 소리 중 가장 먼저 시작한 칸을 다시 써요 (다른 소리는 그대로)
TEST(VoicePool, LimitsTheSameSound) {
    VoicePool pool(8, 1);
    (void)pool.pick(7, 1.0f, 4, 0.0f);         // 칸 0: 다른 소리
    const auto a = pool.pick(3, 1.0f, 2, 0.0f);  // 칸 1
    pool.update(0.1f);
    const auto b = pool.pick(3, 1.0f, 2, 0.0f);  // 칸 2
    pool.update(0.1f);
    const auto c = pool.pick(3, 1.0f, 2, 0.0f);  // 꽉 참: 가장 오래된 칸 1을 끊어요
    EXPECT_EQ(a.voice, 1u);
    EXPECT_EQ(b.voice, 2u);
    EXPECT_EQ(c.voice, 1u);
    EXPECT_TRUE(c.stole);
    EXPECT_EQ(pool.playing(3), 2u);
    EXPECT_EQ(pool.playing(7), 1u);
}

// 칸이 모두 바쁘면 모든 칸 중 가장 먼저 시작한 칸을 끊어요
TEST(VoicePool, StealsTheOldestVoiceWhenFull) {
    VoicePool pool(3, 1);
    for (std::size_t s = 0; s < 3; ++s) {
        (void)pool.pick(s, 5.0f, 4, 0.0f);
        pool.update(0.1f);
    }
    const auto pick = pool.pick(9, 5.0f, 4, 0.0f);
    EXPECT_EQ(pick.voice, 0u);
    EXPECT_TRUE(pick.stole);
    EXPECT_EQ(pool.playing(0), 0u);
    EXPECT_EQ(pool.busy_count(), 3u);
}

// 소리가 끝나면 칸이 비어요. 빠르게(음높이 > 1) 내면 빨리 끝나요
TEST(VoicePool, VoicesFreeUpWhenTheSoundEnds) {
    VoicePool pool(2, 1);
    (void)pool.pick(0, 0.5f, 4, 0.0f);
    pool.update(0.49f);
    EXPECT_EQ(pool.busy_count(), 1u);
    pool.update(0.02f);
    EXPECT_EQ(pool.busy_count(), 0u);
    EXPECT_EQ(pool.pick(1, 0.5f, 4, 0.0f).voice, 0u);  // 빈 칸 0을 다시 써요
}

// 음높이는 늘 1 ± 폭 안이고, 매번 같지는 않아요. 씨앗이 같으면 순서도 같아요
TEST(VoicePool, PitchStaysInsideTheJitter) {
    VoicePool pool(4, 42);
    VoicePool same(4, 42);
    float lowest = 2.0f;
    float highest = 0.0f;
    for (int i = 0; i < 200; ++i) {
        const float pitch = pool.pick(0, 0.1f, 8, 0.05f).pitch;
        EXPECT_FLOAT_EQ(pitch, same.pick(0, 0.1f, 8, 0.05f).pitch);
        EXPECT_GE(pitch, 0.95f);
        EXPECT_LE(pitch, 1.05f);
        lowest = std::min(lowest, pitch);
        highest = std::max(highest, pitch);
    }
    EXPECT_LT(lowest, 0.99f);  // 정말 흩어져요
    EXPECT_GT(highest, 1.01f);
}

TEST(VoicePool, AtLeastOneVoice) {
    VoicePool pool(0, 1);
    EXPECT_EQ(pool.size(), 1u);
    EXPECT_EQ(pool.pick(0, 1.0f, 4, 0.0f).voice, 0u);
}

}  // namespace
