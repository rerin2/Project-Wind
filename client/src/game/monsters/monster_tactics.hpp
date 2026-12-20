#pragma once

// 이 파일은 무엇을 하나요?
// 몬스터가 "어떤 공격을 쓸지"와 "성났는지"를 정하는 도우미 함수들이에요. (19b, 명세 9.6 보스 패턴)
// - 공격마다 쓰는 거리(attack_choices)가 있어요. 주인공과의 거리에 맞는 공격 중 하나를 골라요.
//   맞는 공격이 둘 이상일 때만 주사위를 굴려요. 그래서 공격이 하나뿐인 몬스터는 예전과 똑같이 움직여요.
// - 성남 단계(enrage): HP가 정한 비율 이하가 되면 걸음이 빨라지고 예고·빈틈이 짧아지고 성남 공격이 풀려요.
// 모두 값만 보는 함수라 SDL을 몰라요.

#include "wind/combat/monster_data.hpp"

#include <cstddef>
#include <optional>

namespace wind::game {

class CombatRandom;

// 이 HP면 성났나요? (enrage가 없으면 언제나 아니에요)
[[nodiscard]] bool monster_enraged(const combat::MonsterData& data, int hp);

// 빠르기 배수: 성났으면 enrage.speed_scale, 아니면 1
[[nodiscard]] float monster_tempo(const combat::MonsterData& data, bool enraged);

// 공격 index번의 쓰는 거리 (attack_choices가 모자라면 기본값: 0 ~ attack_range, 언제나)
[[nodiscard]] combat::AttackChoice attack_choice(const combat::MonsterData& data, std::size_t index);

// 주인공이 distance(픽셀)만큼 떨어져 있을 때 쓸 공격 번호. 쓸 수 있는 공격이 없으면 nullopt (더 다가가요).
// 쓸 수 있는 공격이 여럿이면 random으로 고르고, 하나뿐이면 주사위를 굴리지 않아요.
[[nodiscard]] std::optional<std::size_t> choose_attack(const combat::MonsterData& data, float distance,
                                                       bool enraged, CombatRandom& random);

}  // namespace wind::game
