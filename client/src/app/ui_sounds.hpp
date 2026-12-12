#pragma once

// 이 파일은 무엇을 하나요?
// 메뉴 소리 도우미예요. (17c) 타이틀과 필드가 같이 써요.
// 어떤 소리를 낼지는 game/ui/ui_sound_cue가 정하고, 여기서는 그 소리를 소리 담당에게 내 달라고만 해요.

#include "game/ui/ui_sound_cue.hpp"

#include <string_view>

namespace wind::engine {
class SdlAudio;
class InputState;
}  // namespace wind::engine

namespace wind::game {
class InputBindings;
}

namespace wind::client {

// 메뉴를 열 때 나는 소리 (소리 목록 id)
inline constexpr std::string_view kMenuOpenSound = "ui_confirm";

// 이번 장에 누른 키로 메뉴 소리를 내요 (없으면 조용)
void play_ui_cue(engine::SdlAudio& audio, const engine::InputState& input, const game::InputBindings& bindings,
                 game::UiCueKeys keys);

}  // namespace wind::client
