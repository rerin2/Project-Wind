// 이 파일은 무엇을 하나요?
// 걸어서 닿는 칸 계산 (설명은 map_reach.hpp).

#include "wind/world/map_reach.hpp"

#include <array>

namespace wind::world {
namespace {

// 위·아래·왼쪽·오른쪽 한 칸씩
constexpr std::array<TileCoord, 4> kSteps{TileCoord{0, -1}, TileCoord{0, 1}, TileCoord{-1, 0}, TileCoord{1, 0}};

// 맵 안이고 닿은 칸인가요?
bool reached_at(const MapData& map, const std::vector<std::uint8_t>& reached, TileCoord tile) {
    if (!map.in_bounds(tile)) return false;
    const std::size_t i = map.index_of(tile);
    return i < reached.size() && reached[i] != 0;
}

}  // namespace

std::vector<std::uint8_t> reachable_from(const MapData& map, TileCoord from) {
    std::vector<std::uint8_t> reached(map.walkable.size(), 0);
    if (!map.is_walkable(from)) return reached;  // 맵 밖이거나 막힌 칸에서는 아무 데도 못 가요
    // 물웅덩이처럼 퍼져 나가기: 할 일 목록에서 칸을 꺼내 옆 칸을 넣어요 (칸마다 한 번만)
    std::vector<TileCoord> todo{from};
    reached[map.index_of(from)] = 1;
    while (!todo.empty()) {
        const TileCoord tile = todo.back();
        todo.pop_back();
        for (const TileCoord step : kSteps) {
            const TileCoord next{tile.x + step.x, tile.y + step.y};
            if (!map.is_walkable(next)) continue;           // 맵 밖·벽·물·막는 물건
            const std::size_t i = map.index_of(next);
            if (reached[i] != 0) continue;                  // 이미 닿았어요
            reached[i] = 1;
            todo.push_back(next);
        }
    }
    return reached;
}

bool reaches(const MapData& map, const std::vector<std::uint8_t>& reached, TileCoord tile) {
    if (reached_at(map, reached, tile)) return true;
    if (map.is_walkable(tile)) return false;  // 지나갈 수 있는 칸인데 못 닿았으면 정말 못 가요
    for (const TileCoord step : kSteps) {     // 막힌 물건 칸: 옆에 서면 돼요 (말 걸기·때리기)
        if (reached_at(map, reached, {tile.x + step.x, tile.y + step.y})) return true;
    }
    return false;
}

bool reaches_area(const MapData& map, const std::vector<std::uint8_t>& reached, TileCoord min, TileCoord max) {
    for (std::int32_t y = min.y; y <= max.y; ++y) {
        for (std::int32_t x = min.x; x <= max.x; ++x) {
            if (reached_at(map, reached, {x, y})) return true;
        }
    }
    return false;
}

}  // namespace wind::world
