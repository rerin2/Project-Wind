#pragma once

// 이 파일은 무엇을 하나요?
// 대화창을 게임 루프에 잇는 곳이에요. (18a)
// - 필드가 "말을 걸었다"고 알려 주면 그 사람의 얼굴과 대본으로 대화창을 열어요.
// - 키(방향키·Enter·E·공격·Esc)를 대화 입력으로 바꾸고, 글자 소리와 넘기는 소리를 내요.
// - 대화가 끝나면 주인공이 다시 움직이게 해요 (FieldState::end_talk).
//   "상점 열기" 마디로 끝났으면 주인공을 그대로 세워 두고 상점을 넘겨줘요 (take_shop, 18b).
// 열려 있는 동안 게임 루프는 박자를 돌리지 않아요 (시간 정지, 쿠션 메뉴와 같아요).

#include "app/dialogue_view.hpp"
#include "game/ui/dialogue_box.hpp"

#include "wind/shop/shop_data.hpp"

#include <cstddef>
#include <optional>
#include <utility>

namespace wind::engine {
class InputState;
class ResourceManager;
class SdlAudio;
class UiPainter;
}  // namespace wind::engine
namespace wind::game {
class FieldState;
class InputBindings;
class QuestKeeper;
}  // namespace wind::game

namespace wind::client {

class DialoguePanel {
public:
    // 얼굴 그림을 읽을 곳, 소리를 낼 곳, 퀘스트 담당 (18c) (이 패널보다 오래 살아 있어야 해요)
    DialoguePanel(engine::ResourceManager& resources, engine::SdlAudio& audio, game::QuestKeeper& quests)
        : resources_(resources), audio_(audio), quests_(quests) {}

    [[nodiscard]] bool is_open() const { return box_.is_open(); }
    // 창이 조금이라도 보이나요? (내려가는 중 포함: 이동안 HUD를 숨겨요)
    [[nodiscard]] bool visible() const { return view_.visible(); }

    // 열려 있으면 키를 처리해요. Esc를 대화창이 썼으면 true (일시정지 메뉴가 같이 열리지 않게)
    bool handle_input(const engine::InputState& input, const game::InputBindings& bindings, game::FieldState& field);
    // 방금 대화가 상점으로 이어졌으면 그 상점을 한 번 돌려줘요 (18b)
    [[nodiscard]] std::optional<shop::ShopData> take_shop() { return std::exchange(next_shop_, std::nullopt); }
    // 필드의 말 걸기 요청이 있으면 열고, 창과 글자를 진행해요
    void update(float dt_seconds, game::FieldState& field);
    void draw(engine::UiPainter& painter, engine::Vec2 screen) const { view_.draw(painter, screen, box_); }

private:
    engine::ResourceManager& resources_;
    engine::SdlAudio& audio_;
    game::QuestKeeper& quests_;  // 말을 건 일을 알려 주고, 대화창의 퀘스트 질문에 답해요
    game::DialogueBox box_;
    DialogueView view_;
    std::optional<shop::ShopData> shop_;       // 지금 말하는 사람의 상점 (없을 수도 있어요, 18b)
    std::optional<shop::ShopData> next_shop_;  // 대화가 끝나 이제 열어야 할 상점
    std::size_t letters_ = 0;  // 마지막 글자 소리 뒤로 나온 글자 수
};

}  // namespace wind::client
