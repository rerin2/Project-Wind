#pragma once

// 이 파일은 무엇을 하나요?
// 안개 문 그리기예요. (19b, 연출만) 닫힌 문 칸에 보랏빛 안개 벽을 그려요.
// - 닫히면 0.4초 동안 짙어지고, 열리면 0.6초 동안 옅어져요.
// - 안개 띠 세 줄이 천천히 위아래로 일렁여요.
// 규칙(막기·열기)은 BossGate가 해요. 이것은 보기만 하고 아무것도 바꾸지 않아요.
// 더 화려한 등장 장면은 19c에서 해요.

#include "engine/camera/camera2d.hpp"
#include "engine/render/render_queue.hpp"

#include <vector>

namespace wind::game {

class BossGate;

class BossGateView {
public:
    // 화면 한 장마다: 문마다 짙기를 닫힘/열림 쪽으로 옮기고, 일렁임 시계를 흘려요
    void update(float dt_seconds, const std::vector<BossGate>& gates);
    // 그릴 것을 목록에 넣어요 (짙기가 0인 문은 안 그려요). tile_size: 맵 칸 크기 (픽셀)
    void queue(const engine::Camera2D& camera, const std::vector<BossGate>& gates, float tile_size,
               engine::RenderQueue& queue) const;

private:
    std::vector<float> opacity_;  // 문마다 안개 짙기 0~1 (gates와 같은 순서)
    float clock_ = 0.0f;          // 일렁임 시계 (초)
};

}  // namespace wind::game
