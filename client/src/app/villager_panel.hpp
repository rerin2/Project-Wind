#pragma once

// 이 파일은 무엇을 하나요?
// 마을 사람과 마주 선 동안의 창들을 하나로 묶어요. (18b) 게임 루프는 이것 하나만 상대해요.
// 순서: 말 걸기 → 대화창(DialoguePanel) → "상점 열기"로 끝나면 상점(ShopPanel) → 닫으면 주인공이 다시 움직여요.
// 두 창이 같이 키를 받는 일은 없어요.

#include "app/dialogue_panel.hpp"
#include "app/shop_panel.hpp"

namespace wind::client {

class VillagerPanel {
public:
    VillagerPanel(engine::ResourceManager& resources, engine::SdlAudio& audio, ItemSetup& items,
                  game::HeroProgress& progress, game::QuestKeeper& quests)
        : dialogue_(resources, audio, quests), shop_(resources, audio, items, progress) {}

    [[nodiscard]] bool is_open() const { return dialogue_.is_open() || shop_.is_open(); }
    // 창이 조금이라도 보이나요? (이동안 HUD를 숨겨요)
    [[nodiscard]] bool visible() const { return dialogue_.visible() || shop_.visible(); }

    // 열린 창에 키를 넘겨요. Esc를 썼으면 true (일시정지 메뉴가 같이 열리지 않게)
    bool handle_input(const engine::InputState& input, const game::InputBindings& bindings, game::FieldState& field);
    void update(float dt_seconds, game::FieldState& field);
    void draw(engine::UiPainter& painter, engine::Vec2 screen) const;

private:
    DialoguePanel dialogue_;
    ShopPanel shop_;
};

}  // namespace wind::client
