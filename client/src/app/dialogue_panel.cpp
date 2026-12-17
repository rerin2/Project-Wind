// 이 파일은 무엇을 하나요?
// 대화창: 말 걸기 요청 -> 열기, 키 -> 대화 입력, 결과 -> 소리와 끝내기.

#include "app/dialogue_panel.hpp"

#include "engine/audio/sdl_audio.hpp"
#include "engine/input/input_state.hpp"
#include "engine/resources/resource_manager.hpp"
#include "game/input/input_bindings.hpp"
#include "game/quests/quest_keeper.hpp"
#include "game/states/field_state.hpp"

#include <array>
#include <string_view>
#include <utility>

namespace wind::client {
namespace {

constexpr std::string_view kTalkSound = "ui_talk";        // 글자가 나오는 "톡톡"
constexpr std::string_view kMoveSound = "ui_move";        // 선택지 옮기기
constexpr std::string_view kPickSound = "ui_confirm";     // 선택지 고르기
constexpr std::string_view kCloseSound = "ui_back";       // 대화 끝
constexpr std::size_t kLettersPerSound = 3;               // 글자 세 개마다 한 번 (글자마다 내면 시끄러워요)

// 키 동작 -> 대화 입력 (E와 공격 키도 "확인"으로 받아요: 말을 걸던 손 그대로)
constexpr std::array<std::pair<game::Action, game::DialogueInput>, 6> kKeys{{
    {game::Action::UiUp, game::DialogueInput::Up},
    {game::Action::UiDown, game::DialogueInput::Down},
    {game::Action::Confirm, game::DialogueInput::Confirm},
    {game::Action::Interact, game::DialogueInput::Confirm},
    {game::Action::Attack, game::DialogueInput::Confirm},
    {game::Action::Back, game::DialogueInput::Skip},
}};

}  // namespace

bool DialoguePanel::handle_input(const engine::InputState& input, const game::InputBindings& bindings,
                                 game::FieldState& field) {
    if (!box_.is_open()) return false;
    for (const auto& [action, dialogue_input] : kKeys) {
        if (!box_.is_open() || !bindings.pressed(action, input)) continue;
        switch (box_.handle(dialogue_input)) {
            case game::DialogueResult::Moved: audio_.play(kMoveSound); break;
            case game::DialogueResult::Picked: audio_.play(kPickSound); break;
            case game::DialogueResult::Closed:
                if (box_.ended_at_shop() && shop_) {  // 상점으로 이어져요 (18b): 주인공은 아직 서 있어요
                    next_shop_ = std::exchange(shop_, std::nullopt);
                    break;
                }
                audio_.play(kCloseSound);
                field.end_talk();  // 주인공이 다시 움직여요
                break;
            case game::DialogueResult::Revealed:
            case game::DialogueResult::Advanced:  // 다음 말의 글자 소리가 바로 이어져서 따로 안 내요
            case game::DialogueResult::None:
                break;
        }
    }
    return bindings.pressed(game::Action::Back, input);
}

void DialoguePanel::update(float dt_seconds, game::FieldState& field) {
    if (const game::Npc* npc = field.take_talk_request()) {
        view_.show(npc->data.name, resources_.texture(npc->data.portrait));
        quests_.talked_to(npc->data.id);  // "인사하기" 퀘스트가 세요 (18c)
        box_.open(npc->dialogue, &quests_);
        shop_ = npc->shop;
        letters_ = kLettersPerSound;                 // 첫 글자에서 바로 소리가 나게
        if (!box_.is_open()) field.end_talk();       // 빈 대본이면 열리지 않아요 (주인공이 굳지 않게)
    }
    view_.update(dt_seconds, box_);
    if (!view_.settled()) return;  // 창이 다 올라온 뒤부터 글자가 나와요
    letters_ += box_.update(dt_seconds);
    if (letters_ >= kLettersPerSound && box_.is_open() && !box_.fully_shown()) {
        letters_ = 0;
        audio_.play(kTalkSound);
    }
}

}  // namespace wind::client
