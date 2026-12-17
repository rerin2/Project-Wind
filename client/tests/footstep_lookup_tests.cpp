// 이 파일은 무엇을 하나요?
// 발밑 발소리 찾기(footstep_at)를 시험해요. (17d)
// - 위 필름부터 보고, 발소리가 적힌 첫 카드를 골라요 (높은 나무 윗부분은 건너뛰어요)
// - 맵 밖이나 아무것도 안 적혔으면 빈 글자
#include "game/presentation/footstep_lookup.hpp"

#include "wind/world/map.hpp"

#include <gtest/gtest.h>

namespace {

using wind::game::footstep_at;

// 가로 3칸짜리 맵: 땅(풀 1) / 장식(나뭇잎 2, 빈칸, 빈칸) / 높은 필름(나무 윗부분 3, 3, 빈칸)
// 3번째 칸은 땅에 소리 없는 카드(4)
struct Fixture {
    wind::world::MapData map;
    wind::world::Tileset tileset;

    Fixture() {
        map.tile_size = 32;
        map.width = 3;
        map.height = 1;
        map.layers.push_back({"ground", wind::world::RenderLayer::Ground, {1, 1, 4}});
        map.layers.push_back({"decor", wind::world::RenderLayer::GroundDecor, {2, 0, 0}});
        map.layers.push_back({"canopy", wind::world::RenderLayer::HighObjects, {3, 3, 0}});
        tileset.tiles.push_back({1, "grass", true, {}, {}, "step_grass"});
        tileset.tiles.push_back({2, "leaves", true, {}, {}, "step_leaves"});
        tileset.tiles.push_back({3, "canopy", true, {}, {}, ""});
        tileset.tiles.push_back({4, "stone", true, {}, {}, ""});
    }
};

TEST(FootstepLookup, TopmostTileWithFootstepWins) {
    const Fixture f;
    EXPECT_EQ(footstep_at(f.map, f.tileset, {10.0f, 10.0f}), "step_leaves");  // 장식이 땅보다 위
    EXPECT_EQ(footstep_at(f.map, f.tileset, {40.0f, 10.0f}), "step_grass");   // 나무 윗부분은 건너뛰어요
}

TEST(FootstepLookup, EmptyWhenNothingOrOutside) {
    const Fixture f;
    EXPECT_TRUE(footstep_at(f.map, f.tileset, {70.0f, 10.0f}).empty());   // 소리 없는 카드
    EXPECT_TRUE(footstep_at(f.map, f.tileset, {-1.0f, 10.0f}).empty());   // 맵 왼쪽 밖
    EXPECT_TRUE(footstep_at(f.map, f.tileset, {10.0f, 40.0f}).empty());   // 맵 아래 밖
}

}  // namespace
