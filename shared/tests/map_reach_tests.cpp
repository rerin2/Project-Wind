// 이 파일은 무엇을 하나요?
// 걸어서 닿는 칸 계산(map_reach)을 숙제 검사(테스트)해요. (19d)
// - 벽으로 나뉜 방 건너편에는 못 닿아요
// - 대각선 틈으로는 건너가지 않아요
// - 막힌 물건 칸(마을 사람)은 옆 칸에 닿으면 닿은 셈이에요
// - 출구 네모 안에 닿는 칸이 하나라도 있으면 돼요
#include "wind/world/map_reach.hpp"

#include <string>

#include <gtest/gtest.h>

namespace {

using wind::world::MapData;
using wind::world::TileCoord;

// 글자로 맵 만들기: '.' 지나감, '#' 막힘
MapData from_rows(const std::vector<std::string>& rows) {
    MapData map;
    map.tile_size = 16;
    map.height = static_cast<std::int32_t>(rows.size());
    map.width = static_cast<std::int32_t>(rows.front().size());
    for (const auto& row : rows) {
        for (const char c : row) map.walkable.push_back(c == '.' ? 1 : 0);
    }
    return map;
}

TEST(MapReach, WallSplitsTheRooms) {
    const auto map = from_rows({
        "...#...",
        "...#...",
        "...#...",
    });
    const auto reached = wind::world::reachable_from(map, {0, 0});
    EXPECT_TRUE(wind::world::reaches(map, reached, {2, 2}));
    EXPECT_FALSE(wind::world::reaches(map, reached, {4, 0}));  // 벽 건너편
    EXPECT_FALSE(wind::world::reaches_area(map, reached, {4, 0}, {6, 2}));
    EXPECT_TRUE(wind::world::reaches_area(map, reached, {2, 0}, {4, 0}));  // 네모 한 칸이라도
}

TEST(MapReach, NoDiagonalSqueeze) {
    const auto map = from_rows({
        ".#",
        "#.",
    });
    const auto reached = wind::world::reachable_from(map, {0, 0});
    EXPECT_FALSE(wind::world::reaches(map, reached, {1, 1}));
}

TEST(MapReach, BlockedThingIsReachedFromItsSide) {
    const auto map = from_rows({
        "....",
        ".#..",  // (1, 1)은 마을 사람이 막은 칸
        "....",
    });
    const auto reached = wind::world::reachable_from(map, {0, 0});
    EXPECT_TRUE(wind::world::reaches(map, reached, {1, 1}));
    const auto walled = from_rows({
        "#.#",
        "...",
        "...",
    });
    const auto none = wind::world::reachable_from(walled, {0, 2});
    EXPECT_FALSE(wind::world::reaches(walled, none, {5, 5}));  // 맵 밖
}

TEST(MapReach, BlockedStartReachesNothing) {
    const auto map = from_rows({"#.."});
    const auto reached = wind::world::reachable_from(map, {0, 0});
    EXPECT_FALSE(wind::world::reaches(map, reached, {2, 0}));
    EXPECT_FALSE(wind::world::reaches(map, wind::world::reachable_from(map, {9, 9}), {2, 0}));
}

}  // namespace
