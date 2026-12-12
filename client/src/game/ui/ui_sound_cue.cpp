// 이 파일은 무엇을 하나요?
// 메뉴 소리 고르기를 실제로 하는 곳이에요. 규칙은 ui_sound_cue.hpp에 있어요.

#include "game/ui/ui_sound_cue.hpp"

#include "game/input/input_bindings.hpp"

namespace wind::game {

std::optional<UiCue> pick_ui_cue(const engine::InputState& input, const InputBindings& bindings, UiCueKeys keys) {
    auto pressed = [&](Action action) { return bindings.pressed(action, input); };
    // 1) 뒤로 (Esc)
    if (pressed(Action::Back)) return UiCue::Back;
    // 2) 정하기: Enter는 늘, E·J는 그 키를 확인으로 쓰는 메뉴에서만
    const bool menu_keys = keys == UiCueKeys::Menu;
    if (pressed(Action::Confirm) || (menu_keys && (pressed(Action::Interact) || pressed(Action::Attack)))) {
        return UiCue::Confirm;
    }
    // 3) 움직이기: 글자를 치는 중에는 없어요 (W·A·S·D도 글자)
    if (keys == UiCueKeys::Typing) return std::nullopt;
    const bool moved = pressed(Action::UiUp) || pressed(Action::UiDown) || pressed(Action::UiLeft) ||
                       pressed(Action::UiRight) || (menu_keys && pressed(Action::NextTab));
    if (moved) return UiCue::Move;
    return std::nullopt;
}

std::string_view ui_cue_sound(UiCue cue) {
    switch (cue) {
        case UiCue::Move: return "ui_move";
        case UiCue::Confirm: return "ui_confirm";
        case UiCue::Back: return "ui_back";
    }
    return "ui_move";
}

}  // namespace wind::game
