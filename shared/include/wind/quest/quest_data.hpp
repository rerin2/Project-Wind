#pragma once

// 이 파일은 무엇을 하나요?
// 퀘스트 하나의 설계도예요. (명세 11.2, 18c) 파일(content/quests/catalog.json)에 적힌 그대로이고 게임 중에는 안 바뀌어요.
// 종류는 네 가지예요: 몬스터 처치, 아이템 수집, 사람과 대화, 지역 방문. 한 퀘스트의 목표는 모두 같은 종류예요.

#include "wind/items/item_stack.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace wind::quest {

enum class QuestKind : std::uint8_t { Defeat, Collect, Talk, Visit };

// 목표 하나
struct QuestTarget {
    std::string id;          // 몬스터 id, 아이템 id, 주민 id, 또는 맵 파일
    std::string label;       // 화면에 보여 줄 이름 ("초록 슬라임")
    std::int32_t count = 1;  // 몇 번·몇 개 (대화와 방문은 늘 1)
};

struct QuestReward {
    std::int64_t runes = 0;
    std::vector<items::ItemStack> items;
};

struct QuestData {
    std::string id;
    std::string name;
    std::string summary;  // 무엇을 하면 되는지 한두 줄
    std::string after;    // 이 퀘스트의 보상을 받아야 열려요 (비면 처음부터 받을 수 있어요)
    QuestKind kind = QuestKind::Defeat;
    std::vector<QuestTarget> targets;  // 1~4개
    QuestReward reward;
};

}  // namespace wind::quest
