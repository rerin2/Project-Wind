#pragma once

// 이 파일은 무엇을 하나요?
// 게임의 모든 퀘스트 설계도를 적힌 순서대로 모은 목록이에요. (18c) id로 찾아요.

#include "wind/quest/quest_data.hpp"

#include <string_view>
#include <vector>

namespace wind::quest {

class QuestCatalog {
public:
    // 퀘스트를 넣어요. 같은 id가 이미 있으면 넣지 않고 false예요.
    bool add(QuestData quest);
    // 없으면 nullptr
    [[nodiscard]] const QuestData* find(std::string_view id) const;
    [[nodiscard]] const std::vector<QuestData>& all() const { return quests_; }

private:
    std::vector<QuestData> quests_;  // 적힌 순서 (퀘스트 화면도 이 순서로 보여 줘요)
};

}  // namespace wind::quest
