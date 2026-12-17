// 이 파일은 무엇을 하나요?
// 옛 저장을 바뀐 콘텐츠에 맞추기(repair_save)를 저장소의 진짜 콘텐츠로 숙제 검사해요.
// 고친 저장은 늘 확인(check_save_content)까지 통과해야 하고, 표에 없는 모르는 이름은 그대로 손상이어야 해요.
#include "game/save/save_repair.hpp"

#include "engine/map/coordinates.hpp"
#include "game/combat/spell_shelf.hpp"
#include "game/items/weapon_rack.hpp"

#include "wind/content/item_catalog_loader.hpp"
#include "wind/content/map_loader.hpp"
#include "wind/content/quest_loader.hpp"
#include "wind/items/item_catalog.hpp"

#include <gtest/gtest.h>

namespace {

using wind::items::ItemStack;
using wind::save::SaveData;

constexpr const char* kMeadow = "maps/test_meadow.json";
constexpr const char* kVillage = "maps/village.json";

struct World {
    wind::items::ItemCatalog catalog = *wind::content::load_item_catalog(WIND_TEST_CONTENT_DIR).value;
    wind::game::WeaponRack weapons = wind::game::WeaponRack::load(WIND_TEST_CONTENT_DIR, catalog);
    wind::game::SpellShelf spells;
    wind::quest::QuestCatalog quests = *wind::content::load_quest_catalog(WIND_TEST_CONTENT_DIR).value;
    wind::save::SaveAliases aliases;
    std::vector<std::string> notes;

    // 고친 다음 확인까지 통과하나요?
    bool fix(SaveData& data) {
        const wind::game::SaveContent content{WIND_TEST_CONTENT_DIR, catalog, weapons, spells, quests};
        wind::game::repair_save(data, content, aliases, kVillage, notes);
        std::vector<std::string> problems;
        return wind::game::check_save_content(data, content, problems);
    }
};

SaveData good_save() {
    SaveData d;
    d.position = {kMeadow, 208.0f, 408.0f};
    d.last_cushion = wind::save::SavedCushion{kMeadow, "meadow_cushion"};
    d.discovered_cushions = {"meadow_cushion"};
    d.learned_spells = {"star_shard"};
    d.spell_slots = {"star_shard", "", "", ""};
    d.bag.resize(3);
    d.bag[0] = ItemStack{"hp_potion", 3};
    d.quick_slots = {"hp_potion", "", "", ""};
    return d;
}

// 초원의 왼쪽 위 구석은 나무 벽이에요
void put_in_wall(SaveData& data) {
    const auto feet = wind::engine::tile_feet({0, 0}, 32);
    data.position.x = feet.x;
    data.position.y = feet.y;
}

}  // namespace

TEST(SaveRepair, GoodSaveStaysTheSame) {
    World w;
    auto data = good_save();
    EXPECT_TRUE(w.fix(data));
    EXPECT_EQ(data, good_save());
    EXPECT_TRUE(w.notes.empty());
}

TEST(SaveRepair, RenamedItemLoadsAgain) {
    World w;
    auto data = good_save();
    data.bag[1] = ItemStack{"moon_saber", 1};
    data.equipment[0] = "moon_saber";
    w.aliases.items["moon_saber"] = "longsword";
    EXPECT_TRUE(w.fix(data));
    EXPECT_EQ(data.equipment[0], "longsword");
}

TEST(SaveRepair, UnknownNamesStayCorrupt) {
    World w;
    auto data = good_save();
    data.bag[1] = ItemStack{"golden_apple", 1};  // 표에 없어요: 조용히 버리지 않아요
    EXPECT_FALSE(w.fix(data));
    EXPECT_TRUE(data.bag[1].has_value());
    auto lost = good_save();
    lost.position.map = "maps/nowhere.json";
    EXPECT_FALSE(w.fix(lost));
}

TEST(SaveRepair, PositionInAWallMovesToTheLastCushion) {
    World w;
    auto data = good_save();
    put_in_wall(data);
    EXPECT_TRUE(w.fix(data));
    EXPECT_EQ(data.position.map, kMeadow);
    EXPECT_NE(data.position.x, 16.0f);
}

TEST(SaveRepair, WithoutACushionTheMapStartIsUsed) {
    World w;
    auto data = good_save();
    data.last_cushion.reset();
    put_in_wall(data);
    EXPECT_TRUE(w.fix(data));
    EXPECT_FLOAT_EQ(data.position.x, 208.0f);  // 초원의 기본 자리 (6,12 칸)
    EXPECT_FLOAT_EQ(data.position.y, 408.0f);
}

TEST(SaveRepair, RemovedMapFallsBackToTheStartMap) {
    World w;
    auto data = good_save();
    data.position.map = "maps/gone.json";
    data.last_cushion = wind::save::SavedCushion{"maps/gone.json", "meadow_cushion"};
    w.aliases.maps["maps/gone.json"] = std::nullopt;
    EXPECT_TRUE(w.fix(data));
    EXPECT_EQ(data.position.map, kVillage);
}

TEST(SaveRepair, BuriedTraceGivesTheRunesBack) {
    World w;
    auto data = good_save();
    data.runes = 5;
    data.rune_trace = wind::save::SavedTrace{kMeadow, 16.0f, 24.0f, 40};  // 벽 속
    EXPECT_TRUE(w.fix(data));
    EXPECT_FALSE(data.rune_trace.has_value());
    EXPECT_EQ(data.runes, 45);
}

TEST(SaveRepair, LoweredStackLimitLosesNothing) {
    World w;
    auto data = good_save();
    data.bag[0]->count = 65;  // 물약은 20개까지: 20 + 20 + 20 + 5
    EXPECT_TRUE(w.fix(data));
    int total = 0;
    for (const auto& slot : data.bag) total += slot ? slot->count : 0;
    ASSERT_EQ(data.ground.size(), 1u);  // 가방 세 칸이 차서 나머지는 발밑에
    for (const auto& item : data.ground[0].items) total += item.stack.count;
    EXPECT_EQ(total, 65);
    EXPECT_EQ(data.ground[0].map, data.position.map);
}

// 나누면 바닥이 저장 상한을 넘는 때: 다음 저장이 실패하지 않게, 손대지 않고 손상으로 물어봐요
TEST(SaveRepair, TooManyPiecesAreLeftAlone) {
    World w;
    auto data = good_save();
    data.bag.assign(20, ItemStack{"hp_potion", 999});  // 20칸 x 50묶음
    auto before = data;
    EXPECT_FALSE(w.fix(data));
    EXPECT_EQ(data, before);
}

TEST(SaveRepair, UnusableSlotsAreOnlyEmptied) {
    World w;
    auto data = good_save();
    data.quick_slots[1] = "slime_jelly";
    data.learned_spells.push_back("moon_blade");
    data.spell_slots[1] = "moon_blade";  // 요구 지능 14, 지금 10
    EXPECT_TRUE(w.fix(data));
    EXPECT_EQ(data.quick_slots[1], "");
    EXPECT_EQ(data.spell_slots[1], "");
    EXPECT_EQ(data.learned_spells.size(), 2u);  // 배운 것은 그대로
}

// 퀘스트의 목표 수나 개수가 바뀌었으면 맞춰 주고, 다 이뤘는지 다시 정해요 (18c)
TEST(SaveRepair, QuestCountsFollowTheNewGoals) {
    using wind::quest::QuestState;
    World w;
    auto data = good_save();
    data.quests = {{"meadow_slimes", {QuestState::Active, {15}}},           // 예전 목표는 20마리였어요
                   {"village_greeting", {QuestState::Completed, {1}}},      // 인사할 사람이 늘었어요
                   {"sol_forest", {QuestState::RewardClaimed, {}}}};
    EXPECT_TRUE(w.fix(data));
    EXPECT_EQ(data.quests["meadow_slimes"], (wind::quest::QuestEntry{QuestState::Completed, {10}}));
    EXPECT_EQ(data.quests["village_greeting"], (wind::quest::QuestEntry{QuestState::Active, {1, 0}}));
    EXPECT_EQ(data.quests["sol_forest"].state, QuestState::RewardClaimed);
    EXPECT_EQ(w.notes.size(), 2u);
}
