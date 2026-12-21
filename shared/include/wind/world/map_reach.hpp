#pragma once

// 이 파일은 무엇을 하나요?
// "걸어서 갈 수 있나?"를 계산하는 도우미 함수들이에요 (19d, 막히는 곳 찾기).
// - reachable_from: 한 칸에서 위·아래·왼쪽·오른쪽으로 지나갈 수 있는 칸만 밟아 닿는 칸을 모두 표시해요.
//   대각선으로는 건너가지 않아요. 벽 모서리 두 개 사이 틈은 몸이 끼어 못 지나갈 수 있어서, 넉넉하지 않게 셉니다.
// - reaches: 그 칸(막힌 물건 칸이면 바로 옆 칸)에 닿나요? 마을 사람·허수아비는 칸을 막지만 옆에 서면 돼요.
// - reaches_area: 네모(출구 영역) 안에 닿는 칸이 하나라도 있나요?
// 콘텐츠 검사 도구가 맵마다 써요. SDL을 몰라요.

#include "wind/world/map.hpp"

#include <cstdint>
#include <vector>

namespace wind::world {

// from에서 걸어서 닿는 칸 (칸마다 1 = 닿음, map.walkable과 같은 순서). from이 맵 밖이거나 막혔으면 모두 0
[[nodiscard]] std::vector<std::uint8_t> reachable_from(const MapData& map, TileCoord from);

// tile에 닿나요? tile이 막힌 칸(마을 사람 등)이면 위·아래·왼쪽·오른쪽 옆 칸 중 하나에 닿으면 돼요
[[nodiscard]] bool reaches(const MapData& map, const std::vector<std::uint8_t>& reached, TileCoord tile);

// min~max 네모(포함) 안에 닿는 칸이 하나라도 있나요?
[[nodiscard]] bool reaches_area(const MapData& map, const std::vector<std::uint8_t>& reached, TileCoord min,
                                TileCoord max);

}  // namespace wind::world
