// 이 파일은 무엇을 하나요?
// 필드 소리 내기와 맵 음악 바꾸기 (17d). 설명은 field_audio.hpp에 있어요.

#include "app/field_audio.hpp"

#include "engine/audio/sdl_audio.hpp"
#include "game/states/field_state.hpp"

namespace wind::client {
namespace {
constexpr float kMusicFadeSeconds = 1.5f;  // 타이틀↔필드, 맵↔맵 교차 페이드 (타이틀과 같게)
}  // namespace

FieldAudio::FieldAudio(engine::SdlAudio& audio) : audio_(audio) {}

void FieldAudio::update(game::FieldState& field) {
    for (const auto& id : field.take_sounds()) audio_.play(id);  // 휘두름·맞힘·발소리 등
    // 맵 음악: 바뀌었을 때만 알려 줘요 (같은 곡이면 소리 담당도 그대로 두지만, 꺼짐은 매번 부르지 않게)
    const std::string music = field.music();  // 보스 곡·정적일 수도 있어요 (19c)
    if (music_ == music) return;
    music_ = music;
    if (music.empty()) {
        audio_.stop_music(kMusicFadeSeconds);
    } else {
        audio_.play_music(music, kMusicFadeSeconds);
    }
}

}  // namespace wind::client
