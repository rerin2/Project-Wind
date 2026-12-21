#pragma once

// 이 파일은 무엇을 하나요?
// 수정 기둥 그림 도우미 함수들이에요 (19d, 보스 새 공격). 값의 이유는 docs/VISUALS.md "Boss show" 절에 있어요.
// - pillar_height: 솟은 뒤 흐른 시간 → 기둥 높이 비율 0~1 (빨리 솟고, 잠깐 서 있다가, 가라앉아요)
// - queue_crystal_pillar: 바닥 한 점에 수정 기둥 하나 (픽셀 네모 몇 개로 그려요, 주인공과 발 위치로 줄 서기)
// 그림만 그려요. 맞히기는 시뮬레이션(FieldCombat)이 해요.

#include "engine/camera/camera2d.hpp"
#include "engine/core/math.hpp"
#include "engine/render/render_queue.hpp"

namespace wind::game {

// seconds: 기둥이 솟은 뒤 흐른 시간 (초). 0 이하·다 가라앉은 뒤는 0
[[nodiscard]] float pillar_height(float seconds);

// base: 기둥 밑동의 맵 위 위치, height: pillar_height 값
void queue_crystal_pillar(const engine::Camera2D& camera, engine::Vec2 base, float height, engine::RenderQueue& queue);

}  // namespace wind::game
