// 이 파일은 무엇을 하나요?
// 메뉴 소리 도우미를 실제로 하는 곳이에요 (ui_sounds.hpp 설명 참고).

#include "app/ui_sounds.hpp"

#include "engine/audio/sdl_audio.hpp"

namespace wind::client {

void play_ui_cue(engine::SdlAudio& audio, const engine::InputState& input, const game::InputBindings& bindings,
                 game::UiCueKeys keys) {
    if (const auto cue = game::pick_ui_cue(input, bindings, keys)) audio.play(game::ui_cue_sound(*cue));
}

}  // namespace wind::client
