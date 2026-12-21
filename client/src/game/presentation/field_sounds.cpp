// 이 파일은 무엇을 하나요?
// 필드 일 → 소리 id 목록 (17d). 설명은 field_sounds.hpp에 있어요.

#include "game/presentation/field_sounds.hpp"

#include "game/combat/hit_resolution.hpp"
#include "game/entities/player_motion.hpp"
#include "game/states/field_combat.hpp"

#include "wind/combat/attack.hpp"
#include "wind/combat/spell.hpp"

#include <utility>

namespace wind::game {
namespace {
constexpr float kStridePixels = 36.0f;    // 한 걸음 거리: 걷기(110 px/초)면 약 0.33초마다, 달리면 더 자주
constexpr std::size_t kMaxPending = 64;   // 한 번에 모아 둘 수 있는 소리 수 (꺼내지 않아도 끝없이 쌓이지 않게)
}  // namespace

FieldSounds::FieldSounds() : stride_(kStridePixels) {}

void FieldSounds::collect(const FieldCombat& combat, const PlayerMotion& player) {
    if (player.attack_started()) add_swing(player.attack().current());  // 칼 (다음 콤보도 새 휘두름)
    if (player.spell_released()) add_cast(player.caster().spell());     // 빛 탄·달빛 칼날이 나갔어요
    const bool beaming = player.caster().beaming();
    if (beaming && !was_beaming_) add_cast(player.caster().spell());     // 광선은 쏘기 시작할 때 한 번
    was_beaming_ = beaming;
    for (const auto& hit : combat.hits()) add_hit(hit);
    for (std::size_t i = 0; i < combat.hero_hits().size(); ++i) add(kHeroHurtSound);
    for (std::size_t i = 0; i < combat.vanished().size(); ++i) add(kVanishSound);
    for (const auto& burst : combat.bursts()) {  // 수정 기둥이 솟는 소리: 그 공격의 sfx (19d)
        if (burst.index < combat.monsters().size()) add_swing(combat.monsters()[burst.index].attack());
    }
}

void FieldSounds::walk(float distance, bool moving, std::string_view footstep) {
    if (!moving) {
        stride_.reset();  // 다시 걸으면 반 걸음 뒤 첫 발소리
        return;
    }
    if (stride_.advance(distance)) add(footstep);  // 발밑에 발소리가 없으면 빈 id라 조용
}

std::vector<std::string> FieldSounds::take() { return std::exchange(pending_, {}); }

void FieldSounds::add_swing(const combat::AttackData* attack) {
    if (attack != nullptr && attack->sfx) add(*attack->sfx);
}

void FieldSounds::add_cast(const combat::Spell* spell) {
    if (spell != nullptr && spell->sfx) add(*spell->sfx);
}

// 맞힘 소리 + 치명타면 반짝 소리를 겹쳐요
void FieldSounds::add_hit(const HitEvent& hit) {
    add(hit.sound);
    if (hit.critical) add(kCriticalSound);
}

void FieldSounds::add(std::string_view id) {
    if (id.empty() || pending_.size() >= kMaxPending) return;
    pending_.emplace_back(id);
}

}  // namespace wind::game
