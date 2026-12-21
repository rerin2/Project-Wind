#pragma once

// 이 파일은 무엇을 하나요?
// 필드 하나의 보스 싸움을 맡아요 (19b 규칙 + 19c 연출을 잇는 곳).
// - 안개 문 (BossGate, 규칙): 박자마다 닫기·열기. 닫히면 싸움 시작, 열리면 싸움 끝(이김·짐)
// - 안개 그림 (BossGateView), 연출 (BossShow: 등장 장면·보스 바·음악·번쩍임·빛)
// 필드(FieldState)는 이것만 부르고, 앱은 필드를 거쳐 hud()·줌·등장 장면 여부를 봐요.
// field_state.cpp가 300줄을 넘어서 보스 일을 여기로 모았어요.

#include "engine/core/math.hpp"
#include "engine/light/light.hpp"
#include "game/presentation/boss_gate_view.hpp"
#include "game/presentation/boss_show.hpp"
#include "game/world/boss_gate.hpp"

#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace wind::engine {
class Camera2D;
class RenderQueue;
}  // namespace wind::engine

namespace wind::world {
struct MapData;
}

namespace wind::game {

class Monster;

// 박자 하나의 보스 일 (필드가 소리·흔들림·슬로모션을 정해요)
struct BossStep {
    bool fight_started = false;  // 안개 문이 닫혔어요 (등장 장면 시작)
    bool boss_fell = false;      // 보스가 쓰러져 문이 열렸어요
};

class FieldBoss {
public:
    // 맵 안 id로 몬스터 찾기 (없으면 nullptr)
    using MonsterLookup = std::function<Monster*(std::string_view)>;

    // 맵의 boss_gate 물건으로 안개 문을 만들어요 (없으면 보스 일이 없어요)
    explicit FieldBoss(const world::MapData& map);

    // 고정 박자마다: 문 닫기·열기 (hero: 주인공 발, 쓰러졌으면 nullopt)
    BossStep step(world::MapData& map, const MonsterLookup& find, std::optional<engine::Vec2> hero,
                  engine::RectF hero_box);
    // 화면 한 장마다 (진짜 시간): 안개·등장 장면·바·번쩍임
    void update(float dt_seconds, std::span<const Monster> monsters);
    // 안개 그리기
    void queue(const engine::Camera2D& camera, float tile_size, engine::RenderQueue& queue) const;

    [[nodiscard]] BossShow& show() { return show_; }
    [[nodiscard]] const BossShow& show() const { return show_; }
    // 지금 싸우는 보스 (없으면 nullptr)
    [[nodiscard]] const Monster* boss(std::span<const Monster> monsters) const;
    // 보스 몸 가운데 (맵 위). 카메라가 보고 줌이 키울 곳이에요. 보스가 없으면 nullopt
    [[nodiscard]] std::optional<engine::Vec2> boss_body(std::span<const Monster> monsters, float alpha) const;
    // 보스 몸의 빛 (없으면 nullopt)
    [[nodiscard]] std::optional<engine::Light> light(std::span<const Monster> monsters, float alpha) const;

private:
    std::vector<BossGate> gates_;  // 안개 문들 (보스마다 하나). 맵의 "지나갈 수 있나" 표를 바꿔요
    BossGateView gate_view_;       // 안개 그림 (연출만)
    BossShow show_;                // 등장 장면·바·음악·번쩍임·빛 (연출만)
    std::string boss_id_;          // 지금 싸우는 보스 (없으면 빈 글자)
};

}  // namespace wind::game
