// 이 파일은 무엇을 하나요?
// 일시정지 메뉴 퀘스트 탭의 목록 규칙(18d)을 숙제 검사해요.
// - 받은 퀘스트만, 보상 받을 것 → 하는 중 → 끝난 것 순서로
// - 이룬 목표 수, 줄이 많을 때 보일 자리
#include "game/ui/quest_list.hpp"

#include "wind/quest/quest_catalog.hpp"
#include "wind/quest/quest_log.hpp"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace {

using wind::game::list_top;
using wind::game::quest_rows;
using wind::quest::QuestKind;
using wind::quest::QuestState;

wind::quest::QuestCatalog four_quests() {
    wind::quest::QuestCatalog catalog;
    for (const char* id : {"a", "b", "c", "d"}) {
        wind::quest::QuestData quest;
        quest.id = id;
        quest.kind = QuestKind::Defeat;
        quest.targets = {{"slime", "슬라임", 2}, {"bat", "박쥐", 1}};
        catalog.add(std::move(quest));
    }
    return catalog;
}

TEST(QuestList, ShowsOnlyTakenQuestsWithRewardsFirst) {
    const auto catalog = four_quests();
    wind::quest::QuestLog log;
    EXPECT_TRUE(quest_rows(catalog, log).empty());  // 아무것도 안 받았어요
    log.restore({{"a", {QuestState::RewardClaimed, {}}}, {"b", {QuestState::Active, {0, 0}}}, {"d", {QuestState::Completed, {2, 1}}}});
    const auto rows = quest_rows(catalog, log);
    std::string order;
    for (const auto& row : rows) order += row.quest->id;
    EXPECT_EQ(order, "dba");  // 안 받은 c는 없어요
    EXPECT_EQ(rows.front().state, QuestState::Completed);
}

TEST(QuestList, CountsFinishedTargets) {
    const auto catalog = four_quests();
    wind::quest::QuestLog log;
    log.restore({{"a", {QuestState::Active, {2, 0}}}, {"b", {QuestState::RewardClaimed, {}}}});
    EXPECT_EQ(wind::game::targets_done(*catalog.find("a"), log), 1u);
    EXPECT_EQ(wind::game::targets_done(*catalog.find("b"), log), 2u);  // 보상까지 받았으면 다 이룬 거예요
    EXPECT_EQ(wind::game::targets_done(*catalog.find("c"), log), 0u);
}

// 고른 줄은 늘 보이고, 맨 끝 아래로 빈 자리가 생기지 않아요
TEST(QuestList, ScrollKeepsTheFocusedRowVisible) {
    EXPECT_EQ(list_top(3, 4, 4), 0u);
    EXPECT_EQ(list_top(0, 4, 0), 0u);
    for (std::size_t focused = 0; focused < 10; ++focused) {
        const auto top = list_top(focused, 4, 10);
        EXPECT_LE(top, focused);
        EXPECT_LT(focused, top + 4);
        EXPECT_LE(top + 4, 10u);
    }
}

}  // namespace
