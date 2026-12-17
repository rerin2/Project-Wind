#pragma once

// 이 파일은 무엇을 하나요?
// 필드에서 일어난 일을 "낼 소리 id 목록"으로 바꿔요. (17d) 보여 주기(들려주기)만 하고 게임 결과는 안 바꿔요.
// - 칼 휘두름: 공격 데이터 "sfx" (무기마다 달라요)
// - 마술이 나감·광선 시작: 마술 데이터 "sfx"
// - 맞힘: 공격·마술 데이터 "hit_sfx", 치명타면 반짝 소리(hit_crit)를 하나 더
// - 주인공이 맞음(hero_hurt), 구르기(dodge), 몬스터가 사라짐(monster_vanish)
// - 발소리: 걸은 거리마다, 발밑 카드의 "footstep"
// 이 층(game)은 SDL을 모르니까 소리를 직접 내지 않아요. 앱이 화면 한 장마다 take()로 꺼내 소리 담당에게 넘겨요.
// 데이터에 소리 id가 없으면 그 일은 조용해요. 목록에 없는 id는 소리 담당이 한 번 경고하고 넘어가요.

#include "game/presentation/stride_counter.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace wind::combat {
struct AttackData;
struct Spell;
}  // namespace wind::combat

namespace wind::game {

class FieldCombat;
class PlayerMotion;
struct HitEvent;

// 데이터 파일이 없는 일의 소리 id (content/audio/sounds.json에 있어야 해요)
inline constexpr std::string_view kDodgeSound = "dodge";
inline constexpr std::string_view kHeroHurtSound = "hero_hurt";
inline constexpr std::string_view kCriticalSound = "hit_crit";
inline constexpr std::string_view kVanishSound = "monster_vanish";

class FieldSounds {
public:
    FieldSounds();

    // 고정 박자마다 (싸움 계산 바로 뒤): 이번 박자의 휘두름·시전·맞힘·피격·사라짐을 모아 둬요
    void collect(const FieldCombat& combat, const PlayerMotion& player);
    // 화면 한 장마다: 걷거나 달린 거리(픽셀). 멈춰 있으면 moving=false. footstep: 발밑 발소리 id
    void walk(float distance, bool moving, std::string_view footstep);
    // 모아 둔 소리 id를 꺼내요 (꺼내면 비어요)
    [[nodiscard]] std::vector<std::string> take();

    // 일 하나씩 (collect가 부르고, 시험에서도 바로 불러요)
    void add_swing(const combat::AttackData* attack);  // nullptr이면 조용
    void add_cast(const combat::Spell* spell);         // nullptr이면 조용
    void add_hit(const HitEvent& hit);
    void add(std::string_view id);  // 빈 id는 무시. 모아 둔 게 너무 많으면 버려요

private:
    std::vector<std::string> pending_;
    StrideCounter stride_;
    bool was_beaming_ = false;  // 지난 박자에 광선을 쏘고 있었나 (광선은 시작할 때 한 번만 소리)
};

}  // namespace wind::game
