// 이 파일은 무엇을 하나요?
// 말 걸기 흐름: 가까운 사람 찾기 -> E -> 멈춰 서서 바라보기 -> 대화 시작 요청.

#include "game/states/field_talk.hpp"

#include "game/entities/facing.hpp"
#include "game/entities/player_motion.hpp"

#include "wind/log.hpp"

namespace wind::game {

std::optional<std::size_t> FieldTalk::nearest(const PlayerMotion& player) const {
    if (player.dead() || player.rest().active() || player.talking()) return std::nullopt;
    std::optional<std::size_t> best;
    float best_distance = kTalkRange;  // 이보다 멀면 못 걸어요
    for (std::size_t i = 0; i < npcs_.size(); ++i) {
        const float distance = engine::length(npcs_[i].feet - player.mover().feet());
        if (distance > best_distance) continue;
        best_distance = distance;
        best = i;
    }
    return best;
}

void FieldTalk::step(PlayerMotion& player) {
    if (!std::exchange(interact_, false)) return;  // 이번 박자의 E (한 번만)
    const auto index = nearest(player);
    if (!index) return;  // 그 사이 멀어졌어요
    const Npc& npc = npcs_[*index];
    // 상대 쪽을 바라봐요. 공격·구르기 중이면 begin_talk가 거절해요 (끝나고 다시 누르면 돼요)
    const auto facing = facing_from_vector(npc.feet - player.mover().feet(), player.mover().facing());
    if (!player.begin_talk(facing)) return;
    request_ = index;
    log::info("Talking to '{}'", npc.id);
}

const Npc* FieldTalk::take_request() {
    const auto index = std::exchange(request_, std::nullopt);
    return index ? &npcs_[*index] : nullptr;
}

}  // namespace wind::game
