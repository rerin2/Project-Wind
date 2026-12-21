// 이 파일은 무엇을 하나요?
// 수정 기둥 그림 (설명은 pillar_marks.hpp).

#include "game/presentation/pillar_marks.hpp"

#include <algorithm>
#include <cmath>

namespace wind::game {
namespace {

// 시간표 (초): 솟기 → 서 있기 → 가라앉기
constexpr float kRiseSeconds = 0.08f;   // 땅에서 튀어나오는 시간 (아주 빠르게)
constexpr float kHoldUntil = 0.45f;     // 다 솟은 채로 서 있는 끝 시각
constexpr float kSinkUntil = 0.75f;     // 다 가라앉는 시각

// 모양 (픽셀): 다 솟았을 때 키 30, 위로 갈수록 좁아지는 수정 세 토막
constexpr float kFullHeight = 30.0f;
constexpr float kBaseWidth = 10.0f;     // 밑 토막 폭
constexpr float kMidWidth = 8.0f;       // 가운데 토막 폭
constexpr float kTipWidth = 4.0f;       // 끝 뾰족 폭
constexpr float kTipHeight = 6.0f;      // 끝 뾰족 키
constexpr float kMidShare = 0.45f;      // 끝을 뺀 몸 중 가운데 토막 몫
constexpr float kEdge = 2.0f;           // 밝은 왼쪽 면·어두운 오른쪽 면 폭
constexpr engine::Color kBody{150, 120, 232, 255};   // 라벤더 수정 (여왕과 같은 색 묶음)
constexpr engine::Color kLight{226, 212, 255, 255};  // 빛 받는 면
constexpr engine::Color kShade{96, 70, 180, 255};    // 그늘 면
constexpr engine::Color kTip{244, 240, 255, 255};    // 반짝이는 끝

// 화면 위 네모 하나 (픽셀에 맞춰). 같은 기둥은 같은 줄 서기 값이라 넣은 순서대로 그려져요
void fill(engine::RenderQueue& queue, float sort_y, float x, float y, float w, float h, engine::Color color) {
    if (w <= 0.0f || h <= 0.0f) return;
    queue.push_fill(engine::DrawLayer::YSorted, sort_y, {std::round(x), std::round(y), w, std::round(h)}, color);
}

// 가운데 x, 아래 y에서 위로 h만큼 토막 하나: 몸 + 왼쪽 밝은 면 + 오른쪽 그늘
void segment(engine::RenderQueue& queue, float sort_y, float cx, float bottom, float width, float h) {
    const float left = cx - width * 0.5f;
    fill(queue, sort_y, left, bottom - h, width, h, kBody);
    fill(queue, sort_y, left, bottom - h, kEdge, h, kLight);
    fill(queue, sort_y, left + width - kEdge, bottom - h, kEdge, h, kShade);
}

}  // namespace

float pillar_height(float seconds) {
    if (seconds <= 0.0f || seconds >= kSinkUntil) return 0.0f;
    if (seconds < kRiseSeconds) return seconds / kRiseSeconds;           // 솟는 중
    if (seconds <= kHoldUntil) return 1.0f;                              // 서 있기
    return 1.0f - (seconds - kHoldUntil) / (kSinkUntil - kHoldUntil);   // 가라앉는 중
}

void queue_crystal_pillar(const engine::Camera2D& camera, engine::Vec2 base, float height,
                          engine::RenderQueue& queue) {
    const float h = std::clamp(height, 0.0f, 1.0f) * kFullHeight;  // 지금 키 (땅 위로 나온 만큼)
    if (h < 1.0f) return;
    const engine::Vec2 screen = camera.world_to_screen(base);
    // 땅에서 솟아요: 아래부터 밑 토막 → 가운데 토막 → 끝. 키가 작으면 위 토막부터 덜 나와요
    const float body = std::max(0.0f, h - kTipHeight);           // 끝을 뺀 몸 키
    const float mid = body * kMidShare;
    const float low = body - mid;
    segment(queue, base.y, screen.x, screen.y, kBaseWidth, low);
    segment(queue, base.y, screen.x, screen.y - low, kMidWidth, mid);
    fill(queue, base.y, screen.x - kTipWidth * 0.5f, screen.y - body - std::min(h, kTipHeight), kTipWidth,
         std::min(h, kTipHeight), kTip);
}

}  // namespace wind::game
