// 이 파일은 무엇을 하나요?
// 월드 깃발(WorldFlags)을 숙제 검사(테스트)해요. (19b)
// - 세우기·찾기, 같은 깃발은 한 번만, 이름 순서 목록, 되살리기
// - 저장 파일이 못 읽는 깃발(빈 id, 64바이트 넘음)은 세우지 않아요
#include "game/world/world_flags.hpp"

#include <gtest/gtest.h>

#include <string>

namespace {

using wind::game::WorldFlags;

TEST(WorldFlags, RaisesOnceAndListsInOrder) {
    WorldFlags flags;
    EXPECT_FALSE(flags.has("boss:cave/cave_queen"));
    EXPECT_TRUE(flags.raise("boss:cave/cave_queen"));
    EXPECT_FALSE(flags.raise("boss:cave/cave_queen"));  // 이미 서 있어요
    EXPECT_TRUE(flags.raise("a_chest"));
    EXPECT_TRUE(flags.has("boss:cave/cave_queen"));
    EXPECT_EQ(flags.ids(), (std::vector<std::string>{"a_chest", "boss:cave/cave_queen"}));
}

TEST(WorldFlags, RefusesIdsTheSaveCannotRead) {
    WorldFlags flags;
    EXPECT_FALSE(flags.raise(""));
    EXPECT_FALSE(flags.raise(std::string(65, 'x')));  // 64바이트 넘음
    EXPECT_TRUE(flags.raise(std::string(64, 'x')));
    EXPECT_EQ(flags.ids().size(), 1u);
}

TEST(WorldFlags, RestoreReplacesEverything) {
    WorldFlags flags;
    (void)flags.raise("old");
    flags.restore({"b", "a", ""});  // 빈 id는 빠져요
    EXPECT_FALSE(flags.has("old"));
    EXPECT_EQ(flags.ids(), (std::vector<std::string>{"a", "b"}));
}

TEST(WorldFlags, BossFlagNamesMapAndBoss) {
    EXPECT_EQ(WorldFlags::boss_flag("cave", "cave_queen"), "boss:cave/cave_queen");
}

}  // namespace
