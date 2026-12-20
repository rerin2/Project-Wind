// 이 파일은 무엇을 하나요?
// 몬스터 공격 고르기와 성남 단계 계산 (monster_tactics.hpp 설명 참고).

#include "game/monsters/monster_tactics.hpp"

#include "game/combat/combat_random.hpp"

#include <algorithm>
#include <vector>

namespace wind::game {

bool monster_enraged(const combat::MonsterData& data, int hp) {
    if (!data.enrage || data.max_hp <= 0) return false;  // 성남 단계가 없는 몬스터
    // HP 비율이 기준 이하면 성나요 (예: 480 중 240 이하 → 0.5 이하)
    return static_cast<float>(hp) <= data.enrage->below_hp * static_cast<float>(data.max_hp);
}

float monster_tempo(const combat::MonsterData& data, bool enraged) {
    return enraged && data.enrage ? data.enrage->speed_scale : 1.0f;
}

combat::AttackChoice attack_choice(const combat::MonsterData& data, std::size_t index) {
    combat::AttackChoice choice;  // 기본값: 0 ~ attack_range, 언제나
    if (index < data.attack_choices.size()) choice = data.attack_choices[index];
    if (choice.max_range <= 0.0f) choice.max_range = data.attack_range;  // 0 = 몬스터의 공격 거리
    return choice;
}

std::optional<std::size_t> choose_attack(const combat::MonsterData& data, float distance, bool enraged,
                                         CombatRandom& random) {
    std::vector<std::size_t> usable;  // 지금 쓸 수 있는 공격 번호들
    for (std::size_t i = 0; i < data.attacks.size(); ++i) {
        const auto choice = attack_choice(data, i);
        if (choice.enraged_only && !enraged) continue;                                // 아직 안 성났어요
        if (distance < choice.min_range || distance > choice.max_range) continue;     // 거리가 안 맞아요
        usable.push_back(i);
    }
    if (usable.empty()) return std::nullopt;     // 쓸 공격이 없으면 더 다가가요
    if (usable.size() == 1) return usable.front();  // 하나뿐이면 주사위 없이 (예전 몬스터와 같은 주사위 순서)
    // 여럿이면 고르게 하나: 0~1 주사위 × 개수의 정수 부분 (1.0이 나와도 넘치지 않게 막아요)
    const auto pick = static_cast<std::size_t>(random.next_unit() * static_cast<float>(usable.size()));
    return usable[std::min(pick, usable.size() - 1)];
}

}  // namespace wind::game
