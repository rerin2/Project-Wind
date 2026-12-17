// 이 파일은 무엇을 하나요?
// 저장 속 옛 이름 바꾸기(apply_aliases)를 숙제 검사해요: 바꾸기, 없애기, 바꾼 뒤 겹침 정리, 흔적 룬 돌려주기.
#include "wind/save/save_aliases.hpp"

#include "wind/progression/rune_wallet.hpp"

#include <gtest/gtest.h>

using wind::save::SaveAliases;
using wind::save::SaveData;

namespace {

SaveData old_save() {
    SaveData d;
    d.position = {"maps/old.json", 10.0f, 20.0f};
    d.last_cushion = wind::save::SavedCushion{"maps/old.json", "old_cushion"};
    d.discovered_cushions = {"old_cushion", "new_cushion"};
    d.learned_spells = {"old_spell", "new_spell"};
    d.spell_slots = {"old_spell", "new_spell", "", ""};
    d.bag = {wind::items::ItemStack{"old_item", 3}, std::nullopt, wind::items::ItemStack{"other", 1}};
    d.equipment = {"old_item", "", "", ""};
    d.quick_slots = {"new_item", "old_item", "", ""};
    d.ground = {{"maps/old.json", {{{"old_item", 1}, 1.0f, 2.0f}}}, {"maps/new.json", {{{"other", 2}, 3.0f, 4.0f}}}};
    d.rune_trace = wind::save::SavedTrace{"maps/old.json", 1.0f, 2.0f, 50};
    d.runes = 100;
    return d;
}

}  // namespace

TEST(SaveAliases, EmptyTableChangesNothing) {
    auto data = old_save();
    std::vector<std::string> notes;
    wind::save::apply_aliases(data, {}, notes);
    EXPECT_EQ(data, old_save());
    EXPECT_TRUE(notes.empty());
}

TEST(SaveAliases, RenamesEverywhereWithoutDuplicates) {
    auto data = old_save();
    SaveAliases aliases;
    aliases.items["old_item"] = "new_item";
    aliases.spells["old_spell"] = "new_spell";
    aliases.cushions["old_cushion"] = "new_cushion";
    aliases.maps["maps/old.json"] = "maps/new.json";
    std::vector<std::string> notes;
    wind::save::apply_aliases(data, aliases, notes);
    EXPECT_EQ(data.bag[0], (wind::items::ItemStack{"new_item", 3}));
    EXPECT_EQ(data.equipment[0], "new_item");
    EXPECT_EQ(data.quick_slots[0], "new_item");
    EXPECT_EQ(data.quick_slots[1], "");  // 같아진 이름은 앞의 것만
    EXPECT_EQ(data.learned_spells, (std::vector<std::string>{"new_spell"}));
    EXPECT_EQ(data.spell_slots[0], "new_spell");
    EXPECT_EQ(data.spell_slots[1], "");
    EXPECT_EQ(data.discovered_cushions, (std::vector<std::string>{"new_cushion"}));
    EXPECT_EQ(data.last_cushion, (wind::save::SavedCushion{"maps/new.json", "new_cushion"}));
    EXPECT_EQ(data.position.map, "maps/new.json");
    EXPECT_EQ(data.rune_trace->map, "maps/new.json");
    ASSERT_EQ(data.ground.size(), 1u);  // 두 맵이 하나가 됐어요
    EXPECT_EQ(data.ground[0].items.size(), 2u);
    EXPECT_FALSE(notes.empty());
}

TEST(SaveAliases, RemovedContentLeavesTheSave) {
    auto data = old_save();
    SaveAliases aliases;
    aliases.items["old_item"] = std::nullopt;
    aliases.spells["old_spell"] = std::nullopt;
    aliases.cushions["old_cushion"] = std::nullopt;
    aliases.maps["maps/old.json"] = std::nullopt;
    std::vector<std::string> notes;
    wind::save::apply_aliases(data, aliases, notes);
    EXPECT_FALSE(data.bag[0].has_value());
    EXPECT_TRUE(data.bag[2].has_value());  // 다른 아이템은 그대로
    EXPECT_EQ(data.equipment[0], "");
    EXPECT_EQ(data.learned_spells, (std::vector<std::string>{"new_spell"}));
    EXPECT_FALSE(data.last_cushion.has_value());
    EXPECT_EQ(data.position.map, "");  // "새 자리를 정해 주세요"
    ASSERT_EQ(data.ground.size(), 1u);
    EXPECT_EQ(data.ground[0].map, "maps/new.json");
    EXPECT_FALSE(data.rune_trace.has_value());
    EXPECT_EQ(data.runes, 150);  // 흔적의 룬은 지갑으로
}

TEST(SaveAliases, RefundStopsAtTheWalletLimit) {
    auto data = old_save();
    data.runes = wind::progression::RuneWallet::kMax - 10;
    std::vector<std::string> notes;
    wind::save::refund_trace(data, notes);
    EXPECT_EQ(data.runes, wind::progression::RuneWallet::kMax);
}

// 퀘스트 이름 (18c): 두 퀘스트를 하나로 합치면 더 나아간 쪽이 남아요 (보상을 두 번 받지 않게)
TEST(SaveAliases, MergedQuestsKeepTheFurtherOne) {
    using wind::quest::QuestState;
    SaveData data;
    data.quests = {{"a_old", {QuestState::RewardClaimed, {}}}, {"new", {QuestState::Active, {1}}}, {"gone", {QuestState::Active, {2}}}};
    SaveAliases aliases;
    aliases.quests = {{"a_old", "new"}, {"gone", std::nullopt}};
    std::vector<std::string> notes;
    wind::save::apply_aliases(data, aliases, notes);
    ASSERT_EQ(data.quests.size(), 1u);
    EXPECT_EQ(data.quests.at("new").state, QuestState::RewardClaimed);
    EXPECT_EQ(notes.size(), 2u);
}
