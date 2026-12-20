// 이 파일은 무엇을 하나요?
// 퀘스트 담당(QuestKeeper)과 대화창을 저장소의 진짜 대화·퀘스트로 이어 숙제 검사해요. (명세 11.2, 18c)
// 네 퀘스트를 받고 → 하고 → 돌아가 보상받는 데까지, 그리고 가방이 가득할 때.
#include "game/quests/quest_keeper.hpp"

#include "game/progression/hero_progress.hpp"
#include "game/states/field_combat.hpp"
#include "game/ui/dialogue_box.hpp"

#include "wind/content/dialogue_loader.hpp"
#include "wind/content/item_catalog_loader.hpp"
#include "wind/content/monster_loader.hpp"
#include "wind/content/quest_loader.hpp"
#include "wind/content/weapon_loader.hpp"
#include "wind/items/inventory.hpp"
#include "wind/items/item_catalog.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <string>

namespace {

using wind::game::DialogueBox;
using wind::game::DialogueInput;
using wind::quest::QuestState;

struct Village {
    wind::items::ItemCatalog items = *wind::content::load_item_catalog(WIND_TEST_CONTENT_DIR).value;
    wind::items::Inventory bag;
    wind::game::HeroProgress progress = *wind::game::HeroProgress::load(WIND_TEST_CONTENT_DIR);
    wind::game::QuestKeeper quests{*wind::content::load_quest_catalog(WIND_TEST_CONTENT_DIR).value, bag, items, progress};
    DialogueBox box;

    QuestState state(std::string_view id) { return quests.log().state(*quests.catalog().find(id)); }

    // 이 사람에게 말을 걸어요. 처음 나온 마디 이름을 돌려줘요
    std::string talk(const std::string& npc) {
        quests.talked_to(npc);
        box.open(*wind::content::load_dialogue_file(WIND_TEST_CONTENT_DIR, "dialogue/" + npc + ".json").value, &quests);
        return box.node().id;
    }
    // 선택지가 나올 때까지 넘기고, 이 글의 선택지를 골라요. 없으면 false
    bool pick(std::string_view text) {
        box.handle(DialogueInput::Skip);
        if (!box.is_open()) return false;
        box.update(1.0f);  // 선택지가 나온 뒤 잠깐 기다려야 눌려요
        const auto& choices = box.choices();
        const auto found = std::ranges::find_if(choices, [&](const auto& c) { return c.text == text; });
        if (found == choices.end()) return false;
        for (auto i = found - choices.begin(); i > 0; --i) box.handle(DialogueInput::Down);
        box.handle(DialogueInput::Confirm);
        return true;
    }
    void leave() { box.handle(DialogueInput::Skip); }
};

TEST(QuestStory, DanuGivesTwoQuestsInARow) {
    Village v;
    EXPECT_EQ(v.talk("danu"), "hello");
    ASSERT_TRUE(v.pick("네, 인사하고 올게요."));
    EXPECT_EQ(v.state("village_greeting"), QuestState::Active);
    v.leave();
    v.talk("moka");
    EXPECT_EQ(v.talk("danu"), "greeting_wait");  // 아직 한 사람 남았어요
    v.talk("sol");
    EXPECT_EQ(v.talk("danu"), "greeting_done");
    EXPECT_EQ(v.progress.runes(), 50);
    EXPECT_EQ(v.bag.count_of("hp_potion"), 2);
    ASSERT_TRUE(v.pick("네, 맡겨 주세요."));  // 보상을 받은 자리에서 바로 다음 부탁
    for (int i = 0; i < 10; ++i) v.quests.defeated("slime_green");
    EXPECT_EQ(v.talk("danu"), "slimes_done");
    EXPECT_EQ(v.progress.runes(), 250);
    EXPECT_EQ(v.talk("danu"), "peace");  // 두 번은 안 줘요
    EXPECT_EQ(v.progress.runes(), 250);
}

TEST(QuestStory, MokaBuysWingsForAReward) {
    Village v;
    ASSERT_TRUE(v.bag.try_add(v.items, "bat_wing", 2));  // 받기 전에 모은 것도 쳐 줘요
    v.talk("moka");
    ASSERT_TRUE(v.pick("도와드릴 일이 있나요?"));
    ASSERT_TRUE(v.pick("네, 구해 올게요."));
    EXPECT_EQ(v.state("moka_wings"), QuestState::Active);
    v.talk("moka");
    EXPECT_FALSE(v.pick("박쥐 날개를 가져왔어요."));  // 아직 안 보이는 선택지
    ASSERT_TRUE(v.bag.try_add(v.items, "bat_wing", 1));
    v.talk("moka");
    ASSERT_TRUE(v.pick("박쥐 날개를 가져왔어요."));
    EXPECT_EQ(v.box.node().id, "wings_done");
    EXPECT_EQ(v.bag.count_of("bat_wing"), 0);  // 건네줬어요
    EXPECT_EQ(v.bag.count_of("mp_potion"), 3);
    EXPECT_EQ(v.progress.runes(), 150);
}

TEST(QuestStory, SolWaitsUntilTheBagHasRoom) {
    Village v;
    v.talk("sol");
    ASSERT_TRUE(v.pick("응, 세상을 돌아다녀."));
    ASSERT_TRUE(v.pick("좋아, 약속!"));
    v.quests.visited("maps/test_meadow.json");
    EXPECT_EQ(v.talk("sol"), "waiting");
    v.quests.visited("maps/test_forest.json");
    while (v.bag.try_add(v.items, "dagger", 1)) {}  // 가방을 가득 채워요 (단검은 한 칸에 하나)
    EXPECT_EQ(v.talk("sol"), "full");
    EXPECT_EQ(v.progress.runes(), 0);  // 룬만 먼저 주지 않아요
    EXPECT_EQ(v.state("sol_forest"), QuestState::Completed);
    ASSERT_TRUE(v.bag.try_remove("dagger", 1));
    EXPECT_EQ(v.talk("sol"), "story");
    EXPECT_EQ(v.progress.runes(), 100);
    EXPECT_EQ(v.talk("sol"), "friend");
}

// 진짜 칼로 슬라임 한 마리를 잡으면, 그 뒤로 시간이 흘러도 꼭 한 마리만 세요
TEST(QuestStory, OneSlainSlimeCountsOnce) {
    Village v;
    v.quests.log().restore({{"meadow_slimes", {QuestState::Active, {0}}}});
    auto slime = wind::content::load_monster_file(WIND_TEST_CONTENT_DIR, "monsters/slime_green.json");
    auto sword = wind::content::load_weapon_file(WIND_TEST_CONTENT_DIR, "weapons/longsword.json");
    ASSERT_TRUE(slime.ok() && sword.ok());
    wind::game::FieldCombat combat({}, 1, 0.0f, {wind::game::Monster("s", std::move(*slime.value), {125.0f, 300.0f})});
    wind::game::PlayerMotion player({100.0f, 300.0f}, wind::world::Direction::Right, wind::game::MovementTuning{},
                                    wind::game::StaminaTuning{}, 0.15, std::move(*sword.value));
    wind::world::MapData map;  // 막힌 곳 없는 20 x 20칸 들판
    map.tile_size = 32;
    map.width = map.height = 20;
    map.walkable.assign(400, 1);
    for (int i = 0; i < 360; ++i) {  // 6초
        player.press_attack();
        player.step(1.0 / 60.0, {}, false, map);
        combat.step(1.0 / 60.0, player, map);
        v.quests.step(combat, "maps/test_meadow.json");
    }
    ASSERT_TRUE(combat.monsters()[0].defeated());
    EXPECT_EQ(v.quests.log().count(*v.quests.catalog().find("meadow_slimes"), 0), 1);
}

// 머리 위 표시 (18d): 줄 퀘스트가 있으면 "!", 하는 중이면 없음, 다 이루면 "?", 보상 뒤 다음 퀘스트가 있으면 다시 "!"
TEST(QuestStory, MarksFollowTheQuestState) {
    using wind::game::QuestMark;
    Village v;
    const auto mark = [&](const std::string& npc) {
        return v.quests.mark_for(*wind::content::load_dialogue_file(WIND_TEST_CONTENT_DIR, "dialogue/" + npc + ".json").value);
    };
    EXPECT_EQ(mark("danu"), QuestMark::Offer);
    EXPECT_EQ(mark("moka"), QuestMark::Offer);
    EXPECT_EQ(mark("sol"), QuestMark::Offer);
    v.quests.log().restore({{"village_greeting", {QuestState::Active, {0, 0}}}, {"sol_forest", {QuestState::RewardClaimed, {}}}});
    EXPECT_EQ(mark("danu"), QuestMark::None);  // 다음 퀘스트는 아직 잠겨 있어요
    EXPECT_EQ(mark("sol"), QuestMark::None);
    v.quests.log().restore({{"village_greeting", {QuestState::Completed, {1, 1}}}});
    EXPECT_EQ(mark("danu"), QuestMark::Reward);
    v.quests.log().restore({{"village_greeting", {QuestState::RewardClaimed, {}}}});
    EXPECT_EQ(mark("danu"), QuestMark::Offer);  // 슬라임 부탁
    v.quests.log().restore({{"village_greeting", {QuestState::RewardClaimed, {}}}, {"meadow_slimes", {QuestState::RewardClaimed, {}}}});
    EXPECT_EQ(mark("danu"), QuestMark::None);
    EXPECT_EQ(v.quests.marks_for({}).size(), 0u);
}

// 대화를 건너뛰어도(Esc) 보상은 빠지지 않아요
TEST(QuestStory, SkippingStillPaysTheReward) {
    Village v;
    v.quests.log().restore({{"village_greeting", {QuestState::RewardClaimed, {}}}, {"meadow_slimes", {QuestState::Completed, {10}}}});
    v.talk("danu");
    v.leave();
    EXPECT_FALSE(v.box.is_open());
    EXPECT_EQ(v.progress.runes(), 200);
}

}  // namespace
