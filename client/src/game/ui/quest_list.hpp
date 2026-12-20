#pragma once

// 이 파일은 무엇을 하나요?
// 일시정지 메뉴 "퀘스트" 탭에 무엇을 어떤 순서로 보여 줄지 정하는 함수 모음이에요. (명세 11.2, 18d)
// - 받은 퀘스트만 보여 줘요. 아직 안 받은 것은 비밀이에요 (마을 사람 머리 위 "!"가 알려 줘요).
// - 순서: 보상을 받을 수 있는 것 → 하는 중 → 끝난 것. 같은 묶음 안에서는 목록 파일에 적힌 순서.
// 그리기는 app 층(menu_quest_page)이 해요.

#include "wind/quest/quest_state.hpp"

#include <cstddef>
#include <vector>

namespace wind::quest {
class QuestCatalog;
class QuestLog;
struct QuestData;
}  // namespace wind::quest

namespace wind::game {

// 목록 한 줄
struct QuestRow {
    const quest::QuestData* quest = nullptr;  // 목록(QuestCatalog)이 가지고 있어요
    quest::QuestState state = quest::QuestState::Active;
};

[[nodiscard]] std::vector<QuestRow> quest_rows(const quest::QuestCatalog& catalog, const quest::QuestLog& log);

// 이룬 목표 수 (예: 두 사람 중 한 사람에게 인사했으면 1)
[[nodiscard]] std::size_t targets_done(const quest::QuestData& quest, const quest::QuestLog& log);

// 줄이 자리보다 많을 때 맨 위에 보일 줄 번호: 고른 줄이 되도록 가운데에 오게 해요
[[nodiscard]] std::size_t list_top(std::size_t focused, std::size_t visible, std::size_t total);

}  // namespace wind::game
