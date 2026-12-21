#pragma once

// 이 파일은 무엇을 하나요?
// 수정 기둥 고리 계산 도우미 함수들이에요 (19d, 보스 새 공격). 공격 데이터의 "ring"을 써요.
// - pillar_points: 고리 위 기둥 자리들. 첫 기둥은 facing 쪽, 나머지는 같은 각도로 돌아가며 놓여요.
// - pillar_hits: 주인공 발 동그라미가 기둥 동그라미 하나라도 닿나요?
// - pillar_push: 맞은 주인공을 밀어낼 방향 (고리 가운데에서 바깥으로)
// SDL을 모르는 시뮬레이션 코드라 테스트할 수 있어요.

#include "engine/core/math.hpp"

#include "wind/combat/attack_patterns.hpp"

#include <span>
#include <vector>

namespace wind::game {

// center를 가운데로 한 고리 위 기둥 자리 ring.count개. facing이 0이면 오른쪽부터 놓아요
[[nodiscard]] std::vector<engine::Vec2> pillar_points(engine::Vec2 center, engine::Vec2 facing,
                                                      const combat::PillarRing& ring);

// 발 동그라미(feet, body_radius)가 기둥 동그라미(points, pillar_radius) 하나라도 닿으면 true
[[nodiscard]] bool pillar_hits(std::span<const engine::Vec2> points, float pillar_radius, engine::Vec2 feet,
                               float body_radius);

// 가운데에서 feet 쪽으로 (길이 1). 딱 겹치면 fallback
[[nodiscard]] engine::Vec2 pillar_push(engine::Vec2 center, engine::Vec2 feet, engine::Vec2 fallback);

}  // namespace wind::game
