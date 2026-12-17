// 이 파일은 무엇을 하나요?
// 퀘스트 목록에 넣기와 찾기.

#include "wind/quest/quest_catalog.hpp"

#include <algorithm>
#include <utility>

namespace wind::quest {

bool QuestCatalog::add(QuestData quest) {
    if (find(quest.id) != nullptr) return false;
    quests_.push_back(std::move(quest));
    return true;
}

const QuestData* QuestCatalog::find(std::string_view id) const {
    const auto it = std::find_if(quests_.begin(), quests_.end(), [&](const QuestData& q) { return q.id == id; });
    return it != quests_.end() ? &*it : nullptr;
}

}  // namespace wind::quest
