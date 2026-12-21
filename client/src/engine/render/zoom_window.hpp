#pragma once

// 이 파일은 무엇을 하나요?
// 화면 줌(19c)에서 "다 그린 화면의 어느 네모를 잘라 화면 가득 키울지"를 계산해요.
// - zoom 2면 화면의 절반 크기 네모를 잘라 2배로 키워요.
// - focus(화면 위 한 점)가 네모 한가운데에 오게 하지만, 네모가 화면 밖으로 나가지 않게 안쪽으로 밀어요.
// - 네모의 왼쪽 위는 정수 픽셀에 맞춰서, 2배 줌일 때 픽셀이 고르게 2배가 돼요 (명세 6.8 "정수 배율").
// SDL을 몰라서 창 없이 테스트할 수 있어요. 실제로 잘라 키우는 일은 Renderer::apply_zoom이 해요.

#include "engine/core/math.hpp"

namespace wind::engine {

inline constexpr float kMaxZoom = 4.0f;  // 이보다 크게는 키우지 않아요

// viewport: 화면 크기, focus: 화면 위 가운데로 둘 점, zoom: 1(그대로)~kMaxZoom
// 돌려주는 값: 잘라 낼 네모 (화면 좌표). zoom이 1 이하거나 이상한 값이면 화면 전체예요.
[[nodiscard]] RectF zoom_window(Vec2 viewport, Vec2 focus, float zoom);

}  // namespace wind::engine
