// 이 파일은 무엇을 하나요?
// 대화창과 상점 사이 이어 주기.

#include "app/villager_panel.hpp"

#include <utility>

namespace wind::client {

bool VillagerPanel::handle_input(const engine::InputState& input, const game::InputBindings& bindings,
                                 game::FieldState& field) {
    if (shop_.is_open()) return shop_.handle_input(input, bindings, field);
    const bool used = dialogue_.handle_input(input, bindings, field);
    // 대화가 상점으로 끝났으면 같은 장에 바로 열어요 (사이에 게임 시간이 흐르지 않게)
    if (auto data = dialogue_.take_shop()) shop_.open(std::move(*data));
    return used;
}

void VillagerPanel::update(float dt_seconds, game::FieldState& field) {
    dialogue_.update(dt_seconds, field);
    shop_.update(dt_seconds);
}

void VillagerPanel::draw(engine::UiPainter& painter, engine::Vec2 screen) const {
    dialogue_.draw(painter, screen);
    shop_.draw(painter, screen);
}

}  // namespace wind::client
