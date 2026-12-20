// 이 파일은 무엇을 하나요?
// 퀘스트 탭의 줄 고르기와 순서, 스크롤 자리 계산.

#include "game/ui/quest_list.hpp"

#include "wind/quest/quest_catalog.hpp"
#include "wind/quest/quest_log.hpp"

#include <algorithm>

namespace wind::game {

std::vector<QuestRow> quest_rows(const quest::QuestCatalog& catalog, const quest::QuestLog& log) {
    std::vector<QuestRow> rows;
    for (const auto group : {quest::QuestState::Completed, quest::QuestState::Active, quest::QuestState::RewardClaimed}) {
        for (const auto& quest : catalog.all()) {
            if (log.state(quest) == group) rows.push_back({&quest, group});
        }
    }
    return rows;
}

std::size_t targets_done(const quest::QuestData& quest, const quest::QuestLog& log) {
    std::size_t done = 0;
    for (std::size_t i = 0; i < quest.targets.size(); ++i) {
        if (log.count(quest, i) >= quest.targets[i].count) ++done;
    }
    return done;
}

std::size_t list_top(std::size_t focused, std::size_t visible, std::size_t total) {
    if (total <= visible) return 0;  // 다 보여요
    const std::size_t above = visible / 2;
    return std::min(focused > above ? focused - above : 0, total - visible);
}

}  // namespace wind::game
