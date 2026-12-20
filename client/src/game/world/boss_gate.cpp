// 이 파일은 무엇을 하나요?
// 안개 문 닫기·열기 규칙 (boss_gate.hpp 설명 참고).

#include "game/world/boss_gate.hpp"

#include "game/monsters/monster.hpp"

#include <algorithm>
#include <limits>
#include <utility>

namespace wind::game {
namespace {

// 칸 가운데의 맵 위 픽셀 위치
engine::Vec2 tile_center(world::TileCoord tile, float size) {
    return {(static_cast<float>(tile.x) + 0.5f) * size, (static_cast<float>(tile.y) + 0.5f) * size};
}

// 칸 네모 (맵 위 픽셀)
engine::RectF tile_rect(world::TileCoord tile, float size) {
    return {static_cast<float>(tile.x) * size, static_cast<float>(tile.y) * size, size, size};
}

}  // namespace

BossGate::BossGate(std::string boss_id, std::vector<world::TileCoord> tiles)
    : boss_id_(std::move(boss_id)), tiles_(std::move(tiles)) {}

std::vector<BossGate> BossGate::from_map(const world::MapData& map) {
    std::vector<BossGate> gates;
    for (const auto& entity : map.entities) {
        if (entity.type != world::EntityType::BossGate) continue;  // 안개 문 칸만
        // 같은 보스를 지키는 문이 이미 있으면 거기에 칸을 더해요
        auto it = std::ranges::find_if(gates, [&entity](const BossGate& g) { return g.boss_id_ == entity.guards; });
        if (it == gates.end()) {
            gates.emplace_back(entity.guards, std::vector<world::TileCoord>{entity.tile});
        } else {
            it->tiles_.push_back(entity.tile);
        }
    }
    return gates;
}

GateChange BossGate::update(world::MapData& map, Monster* boss, std::optional<engine::Vec2> hero,
                            const engine::RectF& hero_box) {
    const bool boss_alive = boss != nullptr && !boss->defeated();
    if (closed_) {
        // 보스가 쓰러졌거나 주인공이 쓰러졌으면 열어요
        if (!boss_alive || !hero) {
            open(map);
            return GateChange::Opened;
        }
        return GateChange::None;
    }
    // 열려 있을 때: 살아 있는 보스 + 주인공이 안쪽에 들어왔으면 닫고 보스를 깨워요
    if (boss_alive && hero && hero_inside(map, *boss, *hero, hero_box)) {
        close(map);
        boss->wake();
        return GateChange::Closed;
    }
    return GateChange::None;
}

bool BossGate::hero_inside(const world::MapData& map, const Monster& boss, engine::Vec2 hero,
                           const engine::RectF& hero_box) const {
    const auto size = static_cast<float>(map.tile_size);
    // 문 칸 중 보스 제자리에서 가장 가까운 칸까지의 거리
    float gate_distance = std::numeric_limits<float>::max();
    for (const auto& tile : tiles_) {
        if (tile_rect(tile, size).intersects(hero_box)) return false;  // 문 칸을 밟고 있으면 가두지 않아요
        gate_distance = std::min(gate_distance, engine::length(tile_center(tile, size) - boss.home()));
    }
    // 주인공이 그 거리보다 한 칸 이상 보스에 가까우면 "안쪽"이에요
    return engine::length(hero - boss.home()) < gate_distance - size;
}

void BossGate::close(world::MapData& map) {
    saved_.clear();
    for (const auto& tile : tiles_) {
        if (!map.in_bounds(tile)) {  // 맵 밖 칸은 없는 셈 (로더가 미리 걸러요)
            saved_.push_back(0);
            continue;
        }
        auto& cell = map.walkable[map.index_of(tile)];
        saved_.push_back(cell);  // 원래 값 기억
        cell = 0;                // 이제 못 지나가요
    }
    closed_ = true;
}

void BossGate::open(world::MapData& map) {
    for (std::size_t i = 0; i < tiles_.size() && i < saved_.size(); ++i) {
        if (map.in_bounds(tiles_[i])) map.walkable[map.index_of(tiles_[i])] = saved_[i];  // 원래대로
    }
    saved_.clear();
    closed_ = false;
}

}  // namespace wind::game
