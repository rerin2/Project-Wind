#pragma once

// 이 파일은 무엇을 하나요?
// 설정 화면이 받는 입력이에요. (17b) 앱이 키를 이것으로 바꿔서 넘겨요.
// 설정 화면(SettingsMenu)과 키 설정 표(KeyBindingSheet)가 같이 써요.

#include <cstdint>

namespace wind::game {

enum class SettingsInput : std::uint8_t {
    Up,       // 위 줄
    Down,     // 아래 줄
    Left,     // 값 줄이기 / 왼쪽 칸
    Right,    // 값 늘리기 / 오른쪽 칸
    Confirm,  // Enter: 고르기
    Back,     // Esc: 뒤로
    Clear,    // Backspace: 키 칸 비우기
};

}  // namespace wind::game
