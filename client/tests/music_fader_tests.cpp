// 이 파일은 무엇을 하나요?
// 음악 교차 페이드(MusicFader) 규칙을 테스트해요. (17c)
#include "engine/audio/music_fader.hpp"

#include <gtest/gtest.h>

#include <cmath>

namespace {

using wind::engine::MusicFader;

// 어느 덱이 이 곡을 트나요 (없으면 -1)
int deck_of(const MusicFader& fader, std::size_t track) {
    for (std::size_t i = 0; i < MusicFader::kDecks; ++i) {
        if (fader.deck(i).track == track) return static_cast<int>(i);
    }
    return -1;
}

// 처음 곡: 0에서 페이드 시간 동안 커져요
TEST(MusicFader, FirstTrackFadesIn) {
    MusicFader fader;
    fader.play(0, 1.0f);
    const int d = deck_of(fader, 0);
    ASSERT_GE(d, 0);
    EXPECT_FLOAT_EQ(fader.gain(static_cast<std::size_t>(d)), 0.0f);
    fader.update(0.5f);
    EXPECT_GT(fader.gain(static_cast<std::size_t>(d)), 0.5f);  // 같은 힘 곡선: 절반이면 약 0.71
    fader.update(0.6f);
    EXPECT_FLOAT_EQ(fader.gain(static_cast<std::size_t>(d)), 1.0f);
    EXPECT_EQ(fader.current(), 0u);
}

// 교차: 새 곡은 커지고 옛 곡은 작아지다 멈춰요. 가운데에서 두 크기의 제곱 합은 1 (소리가 꺼지지 않음)
TEST(MusicFader, CrossfadesAndStopsTheOldTrack) {
    MusicFader fader;
    fader.play(0, 0.0f);
    fader.update(0.016f);
    fader.play(1, 2.0f);
    fader.update(1.0f);
    const auto a = static_cast<std::size_t>(deck_of(fader, 0));
    const auto b = static_cast<std::size_t>(deck_of(fader, 1));
    EXPECT_NEAR(fader.gain(a) * fader.gain(a) + fader.gain(b) * fader.gain(b), 1.0f, 1e-4f);
    fader.update(1.01f);
    EXPECT_EQ(deck_of(fader, 0), -1);  // 옛 곡은 멈췄어요
    EXPECT_FLOAT_EQ(fader.gain(b), 1.0f);
}

// 지금 곡을 또 틀어도 처음부터 다시 시작하지 않아요
TEST(MusicFader, SameTrackDoesNotRestart) {
    MusicFader fader;
    fader.play(0, 1.0f);
    fader.update(1.0f);
    const auto d = static_cast<std::size_t>(deck_of(fader, 0));
    const auto generation = fader.deck(d).generation;
    fader.play(0, 1.0f);
    EXPECT_EQ(fader.deck(d).generation, generation);
    EXPECT_FLOAT_EQ(fader.gain(d), 1.0f);
}

// 작아지던 곡으로 돌아가면 그 자리에서 다시 커져요 (처음부터 다시 시작 안 함)
TEST(MusicFader, ReturningToAFadingTrackResumesIt) {
    MusicFader fader;
    fader.play(0, 0.0f);
    fader.update(0.016f);
    const auto d = static_cast<std::size_t>(deck_of(fader, 0));
    const auto generation = fader.deck(d).generation;
    fader.play(1, 1.0f);
    fader.update(0.5f);
    const float halfway = fader.deck(d).level;
    fader.play(0, 1.0f);
    EXPECT_EQ(fader.deck(d).generation, generation);
    fader.update(0.25f);
    EXPECT_GT(fader.deck(d).level, halfway);
    fader.update(1.0f);
    EXPECT_EQ(deck_of(fader, 1), -1);
    EXPECT_FLOAT_EQ(fader.gain(d), 1.0f);
}

// 덱 두 개가 다 바쁜데 세 번째 곡: 작아지던 덱을 끊고 거기서 새로 시작해요
TEST(MusicFader, ThirdTrackTakesTheFadingDeck) {
    MusicFader fader;
    fader.play(0, 0.0f);
    fader.update(0.016f);
    fader.play(1, 1.0f);
    fader.update(0.3f);
    fader.play(2, 1.0f);
    EXPECT_EQ(deck_of(fader, 0), -1);
    EXPECT_GE(deck_of(fader, 1), 0);
    EXPECT_EQ(fader.current(), 2u);
}

// 끄기: 작아지다가 멈추고, 다시 틀면 처음부터 커져요
TEST(MusicFader, StopFadesOut) {
    MusicFader fader;
    fader.play(0, 0.0f);
    fader.update(0.016f);
    fader.stop(1.0f);
    EXPECT_FALSE(fader.current());
    fader.update(0.5f);
    EXPECT_GE(deck_of(fader, 0), 0);
    fader.update(0.6f);
    EXPECT_EQ(deck_of(fader, 0), -1);
    fader.play(0, 0.0f);
    fader.update(0.016f);
    EXPECT_FLOAT_EQ(fader.gain(static_cast<std::size_t>(deck_of(fader, 0))), 1.0f);
}

}  // namespace
