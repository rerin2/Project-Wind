#pragma once

// 이 파일은 무엇을 하나요?
// 주인공 발밑 칸에서 어떤 발소리를 낼지 찾아요. (17d)
// 위 필름(레이어)부터 내려가며, 그 칸 카드의 "footstep"이 처음 적힌 것을 골라요.
//   예: 풀 위에 꽃(장식 필름)이 있으면 꽃 카드의 발소리, 꽃에 안 적혀 있으면 아래 풀 카드의 발소리
//   나무 윗부분(높은 필름)은 발소리를 안 적어서 그 아래 땅 소리가 나요.

#include "engine/core/math.hpp"

#include <string_view>

namespace wind::world {
struct MapData;
struct Tileset;
}  // namespace wind::world

namespace wind::game {

// 발밑 발소리 id. 맵 밖이거나 아무 카드에도 적혀 있지 않으면 빈 글자예요.
// 돌려준 글자는 tileset 안의 글자를 가리켜요 (tileset이 살아 있는 동안만 써요).
[[nodiscard]] std::string_view footstep_at(const world::MapData& map, const world::Tileset& tileset,
                                           engine::Vec2 feet);

}  // namespace wind::game
