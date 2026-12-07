#pragma once

// 이 파일은 무엇을 하나요?
// 설정 화면 안 "키 설정" 표의 생각하는 부분이에요. (명세 13.3, 17b) 그리기는 app 층이 해요.
// - 줄 = 바꿀 수 있는 동작 16개, 칸 = 동작마다 키 3칸. 방향키로 칸을 옮겨요(위·아래는 끝에서 반대쪽으로).
// - Enter: 그 칸이 "누를 키를 기다려요" 상태가 돼요. 다음에 누른 키가 그 칸에 들어가요.
//   기다리는 중 Esc = 그만두기, Backspace = 칸 비우기, 다른 고정 키(Enter·F키) = 거절(흔들림, 계속 기다려요).
//   이미 다른 칸에 있던 키면 두 칸을 맞바꿔요(KeyBindingSet 규칙).
// - 기다리지 않을 때 Backspace = 칸 비우기, Esc = 설정 첫 화면으로.
// 고치는 것은 설정 화면이 들고 있는 "고치는 중" 키 표예요. 적용하기 전에는 게임에 반영되지 않아요.

#include "engine/input/input_state.hpp"
#include "game/input/key_binding_set.hpp"
#include "game/ui/settings_input.hpp"

#include <cstddef>
#include <cstdint>

namespace wind::game {

class KeyBindingSheet {
public:
    // 입력 하나 처리 (기다리는 중이 아닐 때). Esc로 표를 떠나면 true
    bool handle(SettingsInput input, KeyBindingSet& keys);
    // 기다리는 중에 누른 키 하나 (기다리는 중이 아니면 아무것도 안 해요)
    void capture(engine::Key key, KeyBindingSet& keys);
    // 표를 처음 열 때: 첫 줄 첫 칸, 기다리기 끔
    void reset();

    [[nodiscard]] std::size_t row() const { return row_; }
    [[nodiscard]] std::size_t slot() const { return slot_; }
    [[nodiscard]] bool waiting() const { return waiting_; }
    // 거절 횟수 (늘면 화면이 흔들려요)
    [[nodiscard]] int refused_count() const { return refused_; }
    // 마지막으로 맞바꾼 횟수 (늘면 화면이 "맞바꿨어요"를 잠깐 보여 줘요)
    [[nodiscard]] int swapped_count() const { return swapped_; }

private:
    std::size_t row_ = 0;
    std::size_t slot_ = 0;
    bool waiting_ = false;
    int refused_ = 0;
    int swapped_ = 0;
};

}  // namespace wind::game
