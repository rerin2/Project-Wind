#pragma once

// 이 파일은 무엇을 하나요?
// 메뉴 소리 고르기예요. (17c) 메뉴가 열려 있을 때 이번 장에 누른 키를 보고 낼 소리를 정해요.
// 한 장에 소리는 하나만: 뒤로 > 정하기 > 움직이기 (여러 키를 같이 눌러도 시끄럽지 않게).
// 메뉴마다 받는 키가 달라서 키 모드를 골라요:
//  - Menu: 방향(+ 이동 키)·Tab = 움직이기, Enter·E·J = 정하기, Esc = 뒤로 (타이틀·일시정지·쿠션 메뉴)
//  - Settings: 방향 = 움직이기, Enter = 정하기, Esc = 뒤로 (설정 화면은 E·J를 쓰지 않아요)
//  - Typing: Enter = 정하기, Esc = 뒤로 (이름 입력: W·E·J는 글자라서 소리를 내지 않아요)
// 알려진 한계: 끝 줄에서 더 못 움직여도 "움직이기" 소리가 나요(메뉴가 결과를 알려 주지 않아서).
// SDL 없이 규칙만 있어서 테스트할 수 있어요. 소리 id는 content/audio/sounds.json에 있어요.

#include <cstdint>
#include <optional>
#include <string_view>

namespace wind::engine {
class InputState;
}

namespace wind::game {

class InputBindings;

enum class UiCue : std::uint8_t { Move, Confirm, Back };
enum class UiCueKeys : std::uint8_t { Menu, Settings, Typing };

// 이번 장에 낼 메뉴 소리 (없으면 nullopt)
[[nodiscard]] std::optional<UiCue> pick_ui_cue(const engine::InputState& input, const InputBindings& bindings,
                                               UiCueKeys keys);
// 메뉴 소리 → 소리 목록 id
[[nodiscard]] std::string_view ui_cue_sound(UiCue cue);

}  // namespace wind::game
