// 이 파일은 무엇을 하나요?
// 퀘스트 담당: 게임에서 일어난 일 → 공책, 대화창의 질문 → 답.

#include "game/quests/quest_keeper.hpp"

#include "game/progression/hero_progress.hpp"
#include "game/states/field_combat.hpp"

#include "wind/items/inventory.hpp"
#include "wind/log.hpp"
#include "wind/quest/quest_reward.hpp"

namespace wind::game {

void QuestKeeper::step(const FieldCombat& combat, std::string_view map) {
    // 룬을 준 일 = 쓰러뜨린 일이라 한 마리에 꼭 한 번이에요
    for (const auto& drop : combat.rune_drops()) defeated(combat.monsters()[drop.monster].data().id);
    visited(map);
    log_.sync_items(catalog_, bag_);
}

void QuestKeeper::defeated(std::string_view monster_id) {
    log_.record(catalog_, quest::QuestKind::Defeat, monster_id);
}

void QuestKeeper::visited(std::string_view map) {
    log_.record(catalog_, quest::QuestKind::Visit, map);
}

void QuestKeeper::talked_to(std::string_view npc_id) {
    log_.record(catalog_, quest::QuestKind::Talk, npc_id);
    log_.sync_items(catalog_, bag_);  // 상점에서 방금 팔았을 수도 있어요
}

bool QuestKeeper::holds(const story::QuestCondition& condition) const {
    const auto* quest = catalog_.find(condition.quest);
    return quest != nullptr && log_.state(*quest) == condition.state;  // 모르는 퀘스트는 검사 도구가 잡아요
}

bool QuestKeeper::run(const story::DialogueNode& node) {
    const auto* quest = catalog_.find(node.quest);
    if (quest == nullptr) {
        log::warn("Dialogue node '{}' names unknown quest '{}'", node.id, node.quest);
        return false;
    }
    if (node.action == story::DialogueAction::AcceptQuest) {
        if (!log_.accept(*quest)) return false;
        log::info("Quest '{}' accepted", quest->id);
        log_.sync_items(catalog_, bag_);  // 이미 가진 물건도 바로 세요
        return true;
    }
    const auto result = quest::claim_reward(*quest, log_, progress_.wallet(), bag_, items_);
    if (result != quest::ClaimResult::Done) {
        log::info("Quest '{}' reward not given (reason {})", quest->id, static_cast<int>(result));
        return false;
    }
    log::info("Quest '{}' reward claimed: {} runes (now {})", quest->id, quest->reward.runes, progress_.runes());
    return true;
}

}  // namespace wind::game
