// 이 파일은 무엇을 하나요?
// 발밑 칸의 발소리 id 찾기 (17d). 설명은 footstep_lookup.hpp에 있어요.

#include "game/presentation/footstep_lookup.hpp"

#include "wind/world/map.hpp"

#include <cmath>
#include <cstdint>

namespace wind::game {

// 발 위치(픽셀) → 칸, 그 칸을 위 필름부터 살펴봐요
std::string_view footstep_at(const world::MapData& map, const world::Tileset& tileset, engine::Vec2 feet) {
    if (map.tile_size <= 0) return {};
    const float size = static_cast<float>(map.tile_size);
    const world::TileCoord cell{static_cast<std::int32_t>(std::floor(feet.x / size)),
                                static_cast<std::int32_t>(std::floor(feet.y / size))};
    if (!map.in_bounds(cell)) return {};
    for (auto layer = map.layers.rbegin(); layer != map.layers.rend(); ++layer) {  // 맨 위 필름부터
        const world::TileId tile = map.tile_at(*layer, cell);
        if (tile == world::kEmptyTile) continue;
        const world::TileProperties* props = tileset.find(tile);
        if (props != nullptr && !props->footstep.empty()) return props->footstep;
    }
    return {};
}

}  // namespace wind::game
