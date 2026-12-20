// 이 파일은 무엇을 하나요?
// 보스 처치 기록: 깃발 세우기, 마술 가르치기, 쓰러뜨린 보스 빼기 (boss_record.hpp 설명 참고).

#include "game/world/boss_record.hpp"

#include "game/combat/spell_shelf.hpp"
#include "game/progression/hero_progress.hpp"
#include "game/states/field_combat.hpp"
#include "game/world/world_flags.hpp"

#include "wind/log.hpp"

#include <utility>

namespace wind::game {

BossRecord::BossRecord(WorldFlags& flags, HeroProgress& progress, SpellShelf& spells,
                       std::filesystem::path content_root)
    : flags_(flags), progress_(progress), spells_(spells), content_root_(std::move(content_root)) {}

std::vector<BossDefeat> BossRecord::step(const FieldCombat& combat, std::string_view map_id) {
    std::vector<BossDefeat> defeats;
    // 룬이 나온 일 = 이번 박자에 쓰러진 몬스터 (한 마리 한 번, 룬 0이어도 와요)
    for (const auto& drop : combat.rune_drops()) {
        const Monster& monster = combat.monsters()[drop.monster];
        const auto& boss = monster.data().boss;
        if (!boss) continue;  // 보스만
        // 깃발이 새로 섰을 때만 보상 (같은 보스로 두 번 배우지 않게)
        if (!flags_.raise(WorldFlags::boss_flag(map_id, monster.name()))) continue;
        log::info("Boss '{}' defeated in '{}'", monster.name(), map_id);
        BossDefeat defeat{monster.data().name, {}};
        if (!boss->teaches_spell.empty()) defeat.spell_name = teach(boss->teaches_spell);
        defeats.push_back(std::move(defeat));
    }
    return defeats;
}

std::size_t BossRecord::remove_defeated(std::vector<Monster>& monsters, std::string_view map_id,
                                        const WorldFlags& flags) {
    return std::erase_if(monsters, [&](const Monster& m) {
        return m.boss() && flags.has(WorldFlags::boss_flag(map_id, m.name()));  // 쓰러뜨린 보스
    });
}

std::string BossRecord::teach(const std::string& spell_id) {
    if (!spells_.load(content_root_, spell_id)) return {};  // 못 읽었어요 (이유는 선반이 기록해요)
    const combat::Spell& spell = *spells_.find(spell_id);
    if (!progress_.spells().learn(spell.id)) return {};     // 이미 배운 마술 (상점·--learn)
    // 빈 칸이 있고 지능이 되면 칸에도 넣어요. 아니면 쿠션의 "마술 칸"에서 넣을 수 있어요
    const auto slot = progress_.slot_new_spell(spell.id, spell.intelligence_required);
    log::info("Boss reward: learned {} (slotted: {})", spell.id, slot == progression::SpellBook::SlotResult::Done);
    return spell.name;
}

}  // namespace wind::game
