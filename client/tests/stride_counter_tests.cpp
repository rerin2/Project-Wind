// 이 파일은 무엇을 하나요?
// 걸음 세기(StrideCounter)를 시험해요. (17d 발소리)
// - 출발하면 반 걸음 뒤 첫 걸음, 그다음은 한 걸음마다
// - 멈추면(reset) 다시 반 걸음부터, 이상한 거리(0·음수·NaN)는 무시
#include "game/presentation/stride_counter.hpp"

#include <gtest/gtest.h>

#include <limits>

namespace {

using wind::game::StrideCounter;

TEST(StrideCounter, FirstStepAfterHalfStrideThenEveryStride) {
    StrideCounter stride(30.0f);
    EXPECT_FALSE(stride.advance(10.0f));  // 반 걸음(15)에 못 미침
    EXPECT_TRUE(stride.advance(5.0f));    // 15: 첫 걸음
    EXPECT_FALSE(stride.advance(29.0f));
    EXPECT_TRUE(stride.advance(1.0f));    // 다음 30
}

TEST(StrideCounter, ResetStartsFromHalfStride) {
    StrideCounter stride(30.0f);
    EXPECT_FALSE(stride.advance(14.0f));
    stride.reset();
    EXPECT_TRUE(stride.advance(15.0f));
}

// 한 장이 아주 길어도 소리는 한 번, 남은 거리는 이어가요
TEST(StrideCounter, LongFrameGivesOneStepAndKeepsRemainder) {
    StrideCounter stride(30.0f);
    EXPECT_TRUE(stride.advance(100.0f));  // 15 + 100 = 115 → 남은 25
    EXPECT_TRUE(stride.advance(5.0f));
}

TEST(StrideCounter, IgnoresBadDistances) {
    StrideCounter stride(30.0f);
    EXPECT_FALSE(stride.advance(0.0f));
    EXPECT_FALSE(stride.advance(-50.0f));
    EXPECT_FALSE(stride.advance(std::numeric_limits<float>::quiet_NaN()));
    EXPECT_TRUE(stride.advance(15.0f));  // 이상한 값은 거리를 바꾸지 않았어요
}

}  // namespace
