// 이 파일은 무엇을 하나요?
// 콘텐츠 검사 중 퀘스트 부분이에요. (18c) 퀘스트의 목표와 보상이 진짜 있는지, 받을 곳과 보상받을 곳이 있는지 봐요.
// 몬스터·주민·대화·맵을 모두 읽은 뒤에 불러야 해요.

#include "content_audit.hpp"

#include "wind/content/quest_loader.hpp"

namespace wind::tools {

void ContentAudit::check_quests() {
    ++checked_;
    const std::string file(content::kQuestCatalogPath);
    const auto loaded = content::load_quest_catalog(root_);
    take(loaded.errors);
    if (!loaded.ok()) return;
    for (const auto& quest : loaded.value->all()) {
        quests_.insert(quest.id);
        const std::string field = "quests." + quest.id;
        for (const auto& target : quest.targets) {
            bool known = false;
            switch (quest.kind) {
                case quest::QuestKind::Defeat: known = monsters_.contains(target.id); break;
                case quest::QuestKind::Collect: known = items_.find(target.id) != nullptr; break;
                case quest::QuestKind::Talk: known = npcs_.contains(target.id); break;
                case quest::QuestKind::Visit: known = maps_.contains(target.id); break;
            }
            if (!known) problem(file, field + ".targets", "unknown target: " + target.id);
        }
        for (const auto& item : quest.reward.items) {
            if (items_.find(item.item_id) == nullptr) problem(file, field + ".reward", "unknown item: " + item.item_id);
        }
        // 아무도 안 주거나 보상을 안 주는 퀘스트는 끝낼 수 없어요
        if (!accepted_.contains(quest.id)) problem(file, field, "no dialogue gives this quest");
        if (!claimed_.contains(quest.id)) problem(file, field, "no dialogue pays the reward of this quest");
    }
    for (const auto& [quest, dialogue] : quest_talks_) {
        if (!quests_.contains(quest)) problem(dialogue, "quest", "unknown quest: " + quest);
    }
}

}  // namespace wind::tools
