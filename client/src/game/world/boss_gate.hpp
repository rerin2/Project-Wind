#pragma once

// 이 파일은 무엇을 하나요?
// 보스 방 입구의 "안개 문"이에요. (19b, 개발자와 정함: 들어가면 안개 벽으로 막힘)
// - 맵의 boss_gate 물건(칸마다 하나)을 지키는 보스별로 묶어 문 하나를 만들어요.
// - 평소엔 열려 있어서 지나갈 수 있어요.
// - 주인공이 보스 쪽으로 충분히 들어오면(문보다 한 칸 이상 보스에 가깝고, 문 칸을 밟고 있지 않으면)
//   문 칸을 "못 지나감"으로 바꾸고 잠든 보스를 깨워요.
// - 보스가 쓰러지거나 주인공이 쓰러지면 다시 열어요 (칸을 원래대로 돌려놔요).
// - 이미 쓰러뜨린 보스(맵에 없음)의 문은 언제나 열려 있어요.
// 맵의 "지나갈 수 있나" 표만 바꾸고 그림은 몰라요 (그림은 BossGateView). SDL을 몰라요.

#include "engine/core/math.hpp"

#include "wind/world/map.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace wind::game {

class Monster;

// 이번 박자에 문이 어떻게 됐나 (소리·로그용)
enum class GateChange : std::uint8_t { None, Closed, Opened };

class BossGate {
public:
    // boss_id: 지키는 보스의 맵 안 id, tiles: 문 칸들 (한 칸 이상)
    BossGate(std::string boss_id, std::vector<world::TileCoord> tiles);

    // 맵의 boss_gate 물건을 지키는 보스별로 묶어 문들을 만들어요 (맵 파일에 나온 순서)
    [[nodiscard]] static std::vector<BossGate> from_map(const world::MapData& map);

    // 한 박자.
    // boss: 지키는 보스 (맵에 없으면 nullptr), hero: 주인공 발 (쓰러졌으면 nullopt), hero_box: 주인공 발 상자
    GateChange update(world::MapData& map, Monster* boss, std::optional<engine::Vec2> hero,
                      const engine::RectF& hero_box);

    [[nodiscard]] bool closed() const { return closed_; }
    [[nodiscard]] const std::string& boss_id() const { return boss_id_; }
    [[nodiscard]] const std::vector<world::TileCoord>& tiles() const { return tiles_; }

private:
    // 주인공이 문 안쪽(보스 쪽)에 들어왔나요?
    [[nodiscard]] bool hero_inside(const world::MapData& map, const Monster& boss, engine::Vec2 hero,
                                   const engine::RectF& hero_box) const;
    void close(world::MapData& map);  // 문 칸을 막아요 (원래 값은 기억)
    void open(world::MapData& map);   // 기억해 둔 원래 값으로 돌려놔요

    std::string boss_id_;
    std::vector<world::TileCoord> tiles_;
    std::vector<std::uint8_t> saved_;  // 닫기 전 칸마다의 "지나갈 수 있나" 값 (tiles_와 같은 순서)
    bool closed_ = false;
};

}  // namespace wind::game
