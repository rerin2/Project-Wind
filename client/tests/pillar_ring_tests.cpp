// 이 파일은 무엇을 하나요?
// 수정 기둥 고리 계산(pillar_ring)을 숙제 검사(테스트)해요. (19d)
// - 첫 기둥은 주인공 쪽, 기둥은 고리 위에 같은 간격
// - 고리 안쪽(몸 바로 옆)과 바깥은 안 닿고, 기둥 위는 닿아요
// - 밀어내는 방향은 바깥쪽
#include "game/combat/pillar_ring.hpp"

#include <gtest/gtest.h>

namespace {

using wind::engine::Vec2;

wind::combat::PillarRing ring(int count) { return {count, 64.0f, 16.0f, std::nullopt}; }

TEST(PillarRing, FirstPillarFacesTheHeroAndAllSitOnTheRing) {
    const Vec2 center{100.0f, 100.0f};
    const auto points = wind::game::pillar_points(center, {0.0f, 1.0f}, ring(8));
    ASSERT_EQ(points.size(), 8u);
    EXPECT_NEAR(points[0].x, 100.0f, 0.01f);  // 아래(주인공 쪽)
    EXPECT_NEAR(points[0].y, 164.0f, 0.01f);
    EXPECT_NEAR(points[4].y, 36.0f, 0.01f);   // 반대편
    for (const Vec2 p : points) EXPECT_NEAR(wind::engine::length(p - center), 64.0f, 0.01f);
    EXPECT_TRUE(wind::game::pillar_points(center, {}, ring(0)).empty());
    EXPECT_NEAR(wind::game::pillar_points(center, {}, ring(1))[0].x, 164.0f, 0.01f);  // 방향이 없으면 오른쪽
}

TEST(PillarRing, InsideAndOutsideAreSafe) {
    const Vec2 center{0.0f, 0.0f};
    const auto points = wind::game::pillar_points(center, {1.0f, 0.0f}, ring(8));
    constexpr float kBody = 6.0f;
    EXPECT_TRUE(wind::game::pillar_hits(points, 16.0f, {64.0f, 0.0f}, kBody));   // 기둥 바로 위
    EXPECT_TRUE(wind::game::pillar_hits(points, 16.0f, {84.0f, 0.0f}, kBody));   // 가장자리 (16 + 6 = 22 안)
    EXPECT_FALSE(wind::game::pillar_hits(points, 16.0f, {20.0f, 0.0f}, kBody));  // 몸 바로 옆 (안쪽)
    EXPECT_FALSE(wind::game::pillar_hits(points, 16.0f, {90.0f, 0.0f}, kBody));  // 고리 바깥
}

TEST(PillarRing, PushesOutward) {
    const Vec2 push = wind::game::pillar_push({0.0f, 0.0f}, {0.0f, 50.0f}, {1.0f, 0.0f});
    EXPECT_NEAR(push.y, 1.0f, 0.001f);
    const Vec2 same = wind::game::pillar_push({5.0f, 5.0f}, {5.0f, 5.0f}, {1.0f, 0.0f});
    EXPECT_FLOAT_EQ(same.x, 1.0f);  // 딱 겹치면 받은 방향
}

}  // namespace
