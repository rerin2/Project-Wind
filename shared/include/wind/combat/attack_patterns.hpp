#pragma once

// 이 파일은 무엇을 하나요?
// 보스가 쓰는 특별한 공격 모양 두 가지예요 (19d 보스 새 공격). 공격 파일에서 선택 칸으로 읽어요.
// - AttackChain "chain": 판정이 끝나면 빈틈 없이 다시 조준해서 같은 공격을 또 해요 (연속 돌격).
// - PillarRing "ring": 몬스터 둘레 고리 위에 기둥이 솟아요. 고리 안쪽(몸 바로 옆)과 바깥은 안전해요.
// 값 묶음뿐이라 함수가 없어요. 범위는 docs/ENGINE.md "Attack" 절에 있어요.

#include <optional>
#include <string>

namespace wind::combat {

// 같은 공격을 count번 이어서 해요. 두 번째부터는 예고가 windup초로 짧아요.
struct AttackChain {
    int count = 1;         // 모두 몇 번 (2~5). 빈틈(recovery)은 마지막 뒤에만 와요
    float windup = 0.0f;   // 두 번째부터의 예고 시간 (초)
};

// 몬스터 발을 가운데로 한 고리 위에 기둥 count개가 같은 간격으로 솟아요.
// 첫 기둥은 예고를 시작할 때 주인공 쪽에 놓여요.
struct PillarRing {
    int count = 1;               // 기둥 개수 (1~16)
    float radius = 0.0f;         // 고리 반지름 (픽셀, 발 가운데에서 기둥 가운데까지)
    float pillar_radius = 1.0f;  // 기둥 하나가 닿는 동그라미 반지름 (픽셀)
    std::optional<std::string> burst_fx;  // 솟을 때 기둥마다 튀는 파티클 파일 (선택, 연출만)
};

}  // namespace wind::combat
