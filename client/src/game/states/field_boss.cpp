// 이 파일은 무엇을 하나요?
// 필드의 보스 싸움: 안개 문 규칙과 연출 잇기 (설명은 field_boss.hpp).

#include "game/states/field_boss.hpp"

#include "game/monsters/monster.hpp"

#include "wind/log.hpp"
#include "wind/world/map.hpp"

#include <algorithm>

namespace wind::game {

FieldBoss::FieldBoss(const world::MapData& map) : gates_(BossGate::from_map(map)) {}

BossStep FieldBoss::step(world::MapData& map, const MonsterLookup& find, std::optional<engine::Vec2> hero,
                         engine::RectF hero_box) {
    BossStep result;
    for (auto& gate : gates_) {
        Monster* boss = find(gate.boss_id());
        const GateChange change = gate.update(map, boss, hero, hero_box);
        if (change == GateChange::Closed && boss != nullptr) {
            log::info("Fog gate closed: boss '{}' wakes up", gate.boss_id());
            boss_id_ = gate.boss_id();
            show_.start_fight(*boss);  // 등장 장면 (앱이 그동안 게임 시간을 멈춰요)
            result.fight_started = true;
        }
        if (change == GateChange::Opened) {
            const bool won = boss != nullptr && boss->defeated();  // 보스가 쓰러졌으면 이김, 아니면 주인공이 쓰러짐
            log::info("Fog gate opened ('{}', {})", gate.boss_id(), won ? "boss defeated" : "hero fell");
            if (gate.boss_id() == boss_id_) show_.end_fight(won);
            result.boss_fell = result.boss_fell || won;
        }
    }
    return result;
}

void FieldBoss::update(float dt_seconds, std::span<const Monster> monsters) {
    gate_view_.update(dt_seconds, gates_);  // 안개 짙어지기·걷히기, 일렁임
    show_.update(dt_seconds, boss(monsters));
}

void FieldBoss::queue(const engine::Camera2D& camera, float tile_size, engine::RenderQueue& queue) const {
    gate_view_.queue(camera, gates_, tile_size, queue);
}

const Monster* FieldBoss::boss(std::span<const Monster> monsters) const {
    if (boss_id_.empty()) return nullptr;
    const auto it = std::ranges::find_if(monsters, [this](const Monster& m) { return m.name() == boss_id_; });
    return it == monsters.end() ? nullptr : &*it;
}

std::optional<engine::Vec2> FieldBoss::boss_body(std::span<const Monster> monsters, float alpha) const {
    const Monster* found = boss(monsters);
    if (found == nullptr) return std::nullopt;
    // 발에서 그림 속 발 높이(origin)의 절반 위 = 몸 가운데쯤
    const float half_body = static_cast<float>(found->data().sprite.origin_y) * 0.5f;
    return found->interpolated_feet(alpha) - engine::Vec2{0.0f, half_body};
}

std::optional<engine::Light> FieldBoss::light(std::span<const Monster> monsters, float alpha) const {
    const auto body = boss_body(monsters, alpha);
    if (!body) return std::nullopt;
    return show_.light(boss(monsters), *body);
}

}  // namespace wind::game
