// 이 파일은 무엇을 하나요?
// 퀘스트 공책(QuestLog)의 상태 바뀌기를 숙제 검사해요. (명세 11.2, 18c)
#include "wind/quest/quest_log.hpp"

#include "wind/items/inventory.hpp"

#include <gtest/gtest.h>

namespace {

using namespace wind::quest;

QuestCatalog make_catalog() {
    QuestCatalog catalog;
    catalog.add({.id = "greet", .kind = QuestKind::Talk, .targets = {{"moka", "모카"}, {"sol", "솔"}}});
    catalog.add({.id = "slimes", .after = "greet", .kind = QuestKind::Defeat, .targets = {{"slime", "슬라임", 2}}});
    catalog.add({.id = "wings", .kind = QuestKind::Collect, .targets = {{"wing", "날개", 3}}});
    return catalog;
}

struct Story {
    QuestCatalog catalog = make_catalog();
    QuestLog log;
    const QuestData& quest(std::string_view id) { return *catalog.find(id); }
    QuestState state(std::string_view id) { return log.state(quest(id)); }
};

TEST(QuestLog, TalkQuestNeedsEveryPerson) {
    Story s;
    s.log.record(s.catalog, QuestKind::Talk, "moka");  // 받기 전에 한 일은 안 세요
    EXPECT_TRUE(s.log.accept(s.quest("greet")));
    EXPECT_FALSE(s.log.accept(s.quest("greet")));  // 두 번은 못 받아요
    s.log.record(s.catalog, QuestKind::Talk, "moka");
    s.log.record(s.catalog, QuestKind::Talk, "moka");
    EXPECT_EQ(s.state("greet"), QuestState::Active);
    s.log.record(s.catalog, QuestKind::Defeat, "sol");  // 종류가 달라요
    EXPECT_EQ(s.log.count(s.quest("greet"), 1), 0);
    s.log.record(s.catalog, QuestKind::Talk, "sol");
    EXPECT_EQ(s.state("greet"), QuestState::Completed);
}

TEST(QuestLog, NextQuestOpensAfterTheReward) {
    Story s;
    EXPECT_EQ(s.state("slimes"), QuestState::Locked);
    EXPECT_FALSE(s.log.accept(s.quest("slimes")));
    s.log.restore({{"greet", {QuestState::Completed, {1, 1}}}});
    EXPECT_EQ(s.state("slimes"), QuestState::Locked);  // 이룬 것만으로는 안 열려요
    EXPECT_TRUE(s.log.mark_claimed(s.quest("greet")));
    EXPECT_FALSE(s.log.mark_claimed(s.quest("greet")));  // 보상은 한 번만
    EXPECT_EQ(s.state("slimes"), QuestState::Available);
    EXPECT_EQ(s.log.count(s.quest("greet"), 0), 1);  // 끝난 퀘스트는 다 한 것으로 보여요
}

TEST(QuestLog, DefeatsStopAtTheGoal) {
    Story s;
    s.log.restore({{"slimes", {QuestState::Active, {0}}}});
    for (int i = 0; i < 5; ++i) s.log.record(s.catalog, QuestKind::Defeat, "slime");
    EXPECT_EQ(s.log.count(s.quest("slimes"), 0), 2);
    EXPECT_EQ(s.state("slimes"), QuestState::Completed);
    const auto events = s.log.take_events();
    ASSERT_EQ(events.size(), 3u);  // 1/2, 2/2, 다 이룸
    EXPECT_EQ(events[1].count, 2);
    EXPECT_EQ(events[2].kind, QuestEvent::Kind::Completed);
    EXPECT_TRUE(s.log.take_events().empty());
}

TEST(QuestLog, CollectFollowsTheBag) {
    Story s;
    wind::items::Inventory bag(2);
    bag.place_at(0, {"wing", 5});
    s.log.accept(s.quest("wings"));
    s.log.sync_items(s.catalog, bag);
    EXPECT_EQ(s.log.count(s.quest("wings"), 0), 3);  // 필요한 만큼까지만
    EXPECT_EQ(s.state("wings"), QuestState::Completed);
    bag.try_remove("wing", 4);  // 팔았어요
    s.log.sync_items(s.catalog, bag);
    EXPECT_EQ(s.log.count(s.quest("wings"), 0), 1);
    EXPECT_EQ(s.state("wings"), QuestState::Active);
}

TEST(QuestLog, OddSavedCountsAreLeftAlone) {
    Story s;
    s.log.restore({{"slimes", {QuestState::Active, {}}}});  // 목표 수가 달라요: 칸 밖을 건드리지 않아요
    s.log.record(s.catalog, QuestKind::Defeat, "slime");
    EXPECT_EQ(s.log.count(s.quest("slimes"), 0), 0);
}

}  // namespace
