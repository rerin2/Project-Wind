// 이 파일은 무엇을 하나요?
// 수정 기둥 고리 계산 (설명은 pillar_ring.hpp).

#include "game/combat/pillar_ring.hpp"

#include <cmath>
#include <numbers>

namespace wind::game {

std::vector<engine::Vec2> pillar_points(engine::Vec2 center, engine::Vec2 facing, const combat::PillarRing& ring) {
    std::vector<engine::Vec2> points;
    if (ring.count <= 0) return points;
    // 첫 기둥 각도: facing 방향 (없으면 0 = 오른쪽)
    const float start = engine::length(facing) > 0.0f ? std::atan2(facing.y, facing.x) : 0.0f;
    const float step = 2.0f * std::numbers::pi_v<float> / static_cast<float>(ring.count);  // 기둥 사이 각도
    points.reserve(static_cast<std::size_t>(ring.count));
    for (int i = 0; i < ring.count; ++i) {
        const float angle = start + step * static_cast<float>(i);
        points.push_back({center.x + std::cos(angle) * ring.radius, center.y + std::sin(angle) * ring.radius});
    }
    return points;
}

bool pillar_hits(std::span<const engine::Vec2> points, float pillar_radius, engine::Vec2 feet, float body_radius) {
    const float reach = pillar_radius + body_radius;  // 두 동그라미 가운데가 이만큼 가까우면 닿아요
    for (const engine::Vec2 point : points) {
        const engine::Vec2 gap = feet - point;
        if (gap.x * gap.x + gap.y * gap.y <= reach * reach) return true;  // 제곱끼리 비교 (루트 없이)
    }
    return false;
}

engine::Vec2 pillar_push(engine::Vec2 center, engine::Vec2 feet, engine::Vec2 fallback) {
    const engine::Vec2 out = engine::normalized(feet - center);
    return engine::length(out) > 0.0f ? out : fallback;
}

}  // namespace wind::game
