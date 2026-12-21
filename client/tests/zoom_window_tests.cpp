// 이 파일은 무엇을 하나요?
// 화면 줌에서 잘라 낼 네모(zoom_window)를 숙제 검사(테스트)해요. (19c)
// - 1배 이하면 화면 전체, 2배면 절반 크기
// - 가운데 점이 네모 한가운데에 오고, 화면 끝에서는 안쪽으로 밀려요
// - 왼쪽 위는 정수 픽셀이에요 (2배 줌이 고르게 보이게)
#include "engine/render/zoom_window.hpp"

#include <cmath>

#include <gtest/gtest.h>

namespace {

using wind::engine::Vec2;
using wind::engine::zoom_window;

constexpr Vec2 kScreen{640.0f, 360.0f};

TEST(ZoomWindow, NoZoomIsTheWholeScreen) {
    for (const float zoom : {1.0f, 0.5f, -3.0f, std::nanf("")}) {
        const auto window = zoom_window(kScreen, {100.0f, 50.0f}, zoom);
        EXPECT_FLOAT_EQ(window.x, 0.0f);
        EXPECT_FLOAT_EQ(window.y, 0.0f);
        EXPECT_FLOAT_EQ(window.w, 640.0f);
        EXPECT_FLOAT_EQ(window.h, 360.0f);
    }
}

TEST(ZoomWindow, DoubleZoomCentresOnTheFocus) {
    const auto window = zoom_window(kScreen, {320.0f, 180.0f}, 2.0f);
    EXPECT_FLOAT_EQ(window.w, 320.0f);
    EXPECT_FLOAT_EQ(window.h, 180.0f);
    EXPECT_FLOAT_EQ(window.x, 160.0f);
    EXPECT_FLOAT_EQ(window.y, 90.0f);
}

TEST(ZoomWindow, StaysInsideTheScreen) {
    const auto corner = zoom_window(kScreen, {10.0f, 350.0f}, 2.0f);  // 왼쪽 아래 구석
    EXPECT_FLOAT_EQ(corner.x, 0.0f);
    EXPECT_FLOAT_EQ(corner.y, 180.0f);  // 360 - 180
    const auto right = zoom_window(kScreen, {700.0f, -20.0f}, 2.0f);  // 화면 밖 점도 안쪽으로
    EXPECT_FLOAT_EQ(right.x, 320.0f);
    EXPECT_FLOAT_EQ(right.y, 0.0f);
}

TEST(ZoomWindow, TopLeftIsAWholePixelAndZoomIsCapped) {
    const auto window = zoom_window(kScreen, {300.4f, 171.7f}, 2.0f);
    EXPECT_FLOAT_EQ(window.x, std::round(window.x));
    EXPECT_FLOAT_EQ(window.y, std::round(window.y));
    const auto half_way = zoom_window(kScreen, {320.0f, 180.0f}, 1.5f);  // 커지는 중간에도 화면 안
    EXPECT_LE(half_way.x + half_way.w, 640.0f);
    EXPECT_LE(half_way.y + half_way.h, 360.0f);
    const auto huge = zoom_window(kScreen, {320.0f, 180.0f}, 100.0f);  // 4배까지만
    EXPECT_FLOAT_EQ(huge.w, 160.0f);
}

}  // namespace
