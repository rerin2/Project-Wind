#pragma once

// 이 파일은 무엇을 하나요?
// 몬스터 둘레에 수정 기둥이 막 솟았다는 기록이에요 (19d, 보스 새 공격).
// FieldCombat이 적고, 연출(FieldCombatFx: 흔들림·파티클, FieldSounds: 소리)이 보고 기둥 자리마다 효과를 내요.

#include "engine/core/math.hpp"

#include <cstddef>
#include <vector>

namespace wind::game {

struct PillarBurstEvent {
    std::size_t index = 0;             // FieldCombat::monsters() 안의 몇 번째 몬스터인지
    std::vector<engine::Vec2> points;  // 기둥이 솟은 자리들 (맵 위 픽셀)
};

}  // namespace wind::game
