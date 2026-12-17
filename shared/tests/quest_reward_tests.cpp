// 이 파일은 무엇을 하나요?
// 퀘스트 보상을 숙제 검사해요. (명세 11.2, 18c)
// 가장 중요한 것 둘: 보상은 한 번만, 그리고 실패하면 퀘스트·가방·룬이 하나도 안 바뀌어요.
#include "wind/quest/quest_reward.hpp"

#include "wind/items/inventory.hpp"
#include "wind/items/item_catalog.hpp"
#include "wind/progression/rune_wallet.hpp"
#include "wind/quest/quest_log.hpp"

#include <gtest/gtest.h>

namespace {

using namespace wind::quest;
using wind::items::Inventory;
using wind::progression::RuneWallet;

struct Desk {
    Desk() {
        wind::items::ItemDef potion;
        potion.id = "potion";
        potion.max_stack = 20;
        catalog.add(potion);
        wind::items::ItemDef wing = potion;
        wing.id = "wing";
        catalog.add(wing);
        log.restore({{"wings", {QuestState::Completed, {3}}}});
    }
    ClaimResult claim() { return claim_reward(quest, log, wallet, bag, catalog); }

    wind::items::ItemCatalog catalog;
    QuestData quest{.id = "wings", .kind = QuestKind::Collect, .targets = {{"wing", "날개", 3}},
                    .reward = {150, {{"potion", 2}}}};
    QuestLog log;
    RuneWallet wallet{10};
    Inventory bag{1};
};

TEST(QuestReward, HandsOverItemsAndPaysOnce) {
    Desk d;
    d.bag.place_at(0, {"wing", 3});  // 가방이 꽉 찼지만, 날개를 건네면 자리가 생겨요
    EXPECT_EQ(d.claim(), ClaimResult::Done);
    EXPECT_EQ(d.wallet.amount(), 160);
    EXPECT_EQ(d.bag.count_of("wing"), 0);
    EXPECT_EQ(d.bag.count_of("potion"), 2);
    EXPECT_EQ(d.log.state(d.quest), QuestState::RewardClaimed);
    EXPECT_EQ(d.claim(), ClaimResult::NotCompleted);  // 두 번째는 없어요
    EXPECT_EQ(d.wallet.amount(), 160);
}

TEST(QuestReward, FullBagChangesNothingAndCanBeRetried) {
    Desk d;
    d.bag.place_at(0, {"wing", 4});  // 하나가 남아서 자리가 안 생겨요
    EXPECT_EQ(d.claim(), ClaimResult::BagFull);
    EXPECT_EQ(d.wallet.amount(), 10);
    EXPECT_EQ(d.bag.count_of("wing"), 4);
    EXPECT_EQ(d.log.state(d.quest), QuestState::Completed);
    d.bag.try_remove("wing", 1);
    EXPECT_EQ(d.claim(), ClaimResult::Done);
}

TEST(QuestReward, MissingItemsOrFullWalletChangeNothing) {
    Desk d;
    d.bag.place_at(0, {"wing", 2});  // 공책은 다 모았다는데 가방에는 모자라요
    EXPECT_EQ(d.claim(), ClaimResult::NotCompleted);
    d.bag = Inventory(1);
    d.bag.place_at(0, {"wing", 3});
    d.wallet = RuneWallet(RuneWallet::kMax);
    EXPECT_EQ(d.claim(), ClaimResult::WalletFull);
    EXPECT_EQ(d.bag.count_of("wing"), 3);
    EXPECT_EQ(d.log.state(d.quest), QuestState::Completed);
}

TEST(QuestReward, ActiveQuestPaysNothing) {
    Desk d;
    d.log.restore({{"wings", {QuestState::Active, {3}}}});
    d.bag.place_at(0, {"wing", 3});
    EXPECT_EQ(d.claim(), ClaimResult::NotCompleted);
    EXPECT_EQ(d.bag.count_of("wing"), 3);
}

}  // namespace
