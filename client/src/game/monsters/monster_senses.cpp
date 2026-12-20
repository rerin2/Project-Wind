// 이 파일은 무엇을 하나요?
// 몬스터가 주인공을 알아채고, 다시 알아채고, 계속 쫓을지 정하는 거리 규칙.
// 보스(19b)는 스스로 알아채지 않고(안개 문이 깨워요), 깨어나면 주인공이 있는 한 포기하지 않아요.

#include "game/monsters/monster_senses.hpp"

namespace wind::game {
namespace {

// 두 점 사이 거리
float distance(engine::Vec2 a, engine::Vec2 b) { return engine::length(a - b); }

}  // namespace

bool monster_notices(const combat::MonsterData& data, engine::Vec2 feet, std::optional<engine::Vec2> hero) {
    if (data.boss) return false;  // 보스는 안개 문이 깨울 때까지 잠들어 있어요 (19b)
    return hero.has_value() && distance(*hero, feet) <= data.detect_range;
}

bool monster_notices_while_returning(const combat::MonsterData& data, engine::Vec2 feet, engine::Vec2 home,
                                     std::optional<engine::Vec2> hero) {
    const float territory = data.leash_range - data.attack_range;  // 영역 (추적 한계 − 공격 거리)
    return monster_notices(data, feet, hero) && distance(*hero, home) <= territory;
}

bool monster_can_keep_chasing(const combat::MonsterData& data, engine::Vec2 feet, engine::Vec2 home,
                              std::optional<engine::Vec2> hero) {
    if (data.boss) return hero.has_value();  // 보스는 문 닫힌 방에서 끝까지 싸워요 (19b). 주인공이 쓰러지면 돌아가요
    return hero.has_value() && distance(feet, home) <= data.leash_range && distance(*hero, feet) <= data.leash_range;
}

}  // namespace wind::game
