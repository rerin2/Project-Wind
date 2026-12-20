// 이 파일은 무엇을 하나요?
// 보스 처치 기록(BossRecord)을 진짜 수정 여왕 데이터로 숙제 검사(테스트)해요. (19b)
// - 보스가 쓰러지면 깃발이 서고 혜성 광선을 배워요 (한 번만)
// - 보스가 아닌 몬스터는 깃발도 마술도 없어요
// - 깃발이 선 보스는 맵을 읽을 때 빠져요 (다시 안 나와요)
#include "game/world/boss_record.hpp"

#include "game/combat/spell_shelf.hpp"
#include "game/entities/player_motion.hpp"
#include "game/progression/hero_progress.hpp"
#include "game/states/field_combat.hpp"
#include "game/world/world_flags.hpp"

#include "wind/content/monster_loader.hpp"

#include <gtest/gtest.h>

namespace {

using wind::game::BossRecord;
using wind::game::FieldCombat;
using wind::game::Monster;
using wind::game::WorldFlags;

constexpr float kDt = 1.0f / 60.0f;

wind::world::MapData open_map() {
    wind::world::MapData map;
    map.tile_size = 32;
    map.width = 30;
    map.height = 20;
    map.walkable.assign(600, 1);
    return map;
}

Monster load(const char* name, const char* path, wind::engine::Vec2 home) {
    auto data = wind::content::load_monster_file(WIND_TEST_CONTENT_DIR, path);
    EXPECT_TRUE(data.ok()) << path;
    return Monster(name, data.ok() ? *data.value : wind::combat::MonsterData{}, home);
}

wind::game::PlayerMotion make_hero() {
    return wind::game::PlayerMotion({64.0f, 64.0f}, wind::world::Direction::Right, wind::game::MovementTuning{},
                                    wind::game::StaminaTuning{}, 0.15);
}

// 맵 하나의 싸움: 멀리 있는 여왕과 슬라임. kill이면 그 몬스터를 한 방에 쓰러뜨리고 한 박자 돌려요
struct Fight {
    FieldCombat combat{{}, 1, 0.0f,
                       {load("cave_queen", "monsters/crystal_queen.json", {600.0f, 400.0f}),
                        load("slime", "monsters/slime_green.json", {600.0f, 100.0f})}};
    wind::game::PlayerMotion hero = make_hero();
    wind::world::MapData map = open_map();

    void kill(std::string_view name) {
        Monster* m = combat.monster_named(name);
        ASSERT_NE(m, nullptr);
        (void)m->take_damage(m->max_hp());
        combat.step(kDt, hero, map);  // 이 박자에 룬이 나와요 (= 쓰러진 일)
    }
};

TEST(BossRecord, DefeatRaisesFlagAndTeachesSpellOnce) {
    auto progress = wind::game::HeroProgress::load(WIND_TEST_CONTENT_DIR);
    ASSERT_TRUE(progress.has_value());
    WorldFlags flags;
    wind::game::SpellShelf shelf;
    BossRecord record(flags, *progress, shelf, WIND_TEST_CONTENT_DIR);
    Fight fight;
    fight.kill("cave_queen");
    const auto defeats = record.step(fight.combat, "cave");
    ASSERT_EQ(defeats.size(), 1u);
    EXPECT_EQ(defeats[0].boss_name, "수정 여왕 갑옷벌레");
    EXPECT_EQ(defeats[0].spell_name, "혜성 광선");
    EXPECT_TRUE(flags.has("boss:cave/cave_queen"));
    EXPECT_TRUE(progress->spells().knows("comet_beam"));
    // 같은 박자 기록을 다시 봐도 두 번 주지 않아요
    EXPECT_TRUE(record.step(fight.combat, "cave").empty());
}

TEST(BossRecord, OrdinaryMonsterGivesNoFlag) {
    auto progress = wind::game::HeroProgress::load(WIND_TEST_CONTENT_DIR);
    ASSERT_TRUE(progress.has_value());
    WorldFlags flags;
    wind::game::SpellShelf shelf;
    BossRecord record(flags, *progress, shelf, WIND_TEST_CONTENT_DIR);
    Fight fight;
    fight.kill("slime");
    EXPECT_TRUE(record.step(fight.combat, "cave").empty());
    EXPECT_TRUE(flags.ids().empty());
    EXPECT_FALSE(progress->spells().knows("comet_beam"));
}

TEST(BossRecord, AlreadyKnownSpellIsNotAnnounced) {
    auto progress = wind::game::HeroProgress::load(WIND_TEST_CONTENT_DIR);
    ASSERT_TRUE(progress.has_value());
    (void)progress->spells().learn("comet_beam");  // 시험용 --learn 등으로 이미 배움
    WorldFlags flags;
    wind::game::SpellShelf shelf;
    BossRecord record(flags, *progress, shelf, WIND_TEST_CONTENT_DIR);
    Fight fight;
    fight.kill("cave_queen");
    const auto defeats = record.step(fight.combat, "cave");
    ASSERT_EQ(defeats.size(), 1u);
    EXPECT_TRUE(defeats[0].spell_name.empty());  // 새로 배운 게 없어요
    EXPECT_TRUE(flags.has("boss:cave/cave_queen"));
}

TEST(BossRecord, DefeatedBossIsLeftOutOnlyOnItsMap) {
    WorldFlags flags;
    (void)flags.raise(WorldFlags::boss_flag("cave", "cave_queen"));
    std::vector<Monster> monsters{load("cave_queen", "monsters/crystal_queen.json", {0.0f, 0.0f}),
                                  load("slime", "monsters/slime_green.json", {0.0f, 0.0f})};
    auto other_map = monsters;
    EXPECT_EQ(BossRecord::remove_defeated(monsters, "cave", flags), 1u);
    ASSERT_EQ(monsters.size(), 1u);
    EXPECT_EQ(monsters[0].name(), "slime");
    EXPECT_EQ(BossRecord::remove_defeated(other_map, "deep_cave", flags), 0u);  // 다른 맵의 같은 id는 그대로
}

}  // namespace
