// 이 파일은 무엇을 하나요?
// 화면 줌에서 잘라 낼 네모 계산 (설명은 zoom_window.hpp).

#include "engine/render/zoom_window.hpp"

#include <algorithm>
#include <cmath>

namespace wind::engine {

RectF zoom_window(Vec2 viewport, Vec2 focus, float zoom) {
    if (!(zoom > 1.0f)) return {0.0f, 0.0f, viewport.x, viewport.y};  // 1 이하·NaN: 화면 전체
    zoom = std::min(zoom, kMaxZoom);
    const float w = viewport.x / zoom;  // 잘라 낼 네모 크기
    const float h = viewport.y / zoom;
    // focus를 가운데로, 그러나 화면 안쪽에 머물게 (0 ~ 화면 - 네모)
    const float x = std::clamp(focus.x - w * 0.5f, 0.0f, viewport.x - w);
    const float y = std::clamp(focus.y - h * 0.5f, 0.0f, viewport.y - h);
    // 왼쪽 위를 정수 픽셀에 맞춰요 (반올림해도 화면 안: 끝은 정수인 viewport - w 이하로 다시 자름)
    return {std::min(std::round(x), std::floor(viewport.x - w)), std::min(std::round(y), std::floor(viewport.y - h)), w,
            h};
}

}  // namespace wind::engine
