// 이 파일은 무엇을 하나요?
// 키보드 출석부(InputState)에 적고, 읽는 방법을 실제로 적은 곳이에요.

#include "engine/input/input_state.hpp"

#include "engine/input/key_names.hpp"

namespace wind::engine {

// 디버그 화면용 키 이름: 키 이름표(key_names)의 보여 줄 이름과 같아요 (17b)
std::string_view to_string(Key key) {
    return key_label(key);
}

// 새 장이 시작되면 "방금 눌렀음/뗐음" 표시만 지워요. "누르고 있음"은 그대로 둬요.
void InputState::begin_frame() {
    pressed_.fill(false);
    released_.fill(false);
    typed_.clear();    // 확정된 글자는 한 장 동안만 (조합 중인 글자는 남겨요)
    backspaces_ = 0;
}

void InputState::set_key(Key key, bool down) {
    if (key == Key::Unknown || key == Key::Count) {
        return;  // 모르는 키는 무시해요
    }
    const auto i = index(key);
    // 안 눌려 있다가 눌리면 "방금 눌렀음", 눌려 있다가 떼면 "방금 뗐음"
    if (down && !held_[i]) {
        pressed_[i] = true;
    } else if (!down && held_[i]) {
        released_[i] = true;
    }
    held_[i] = down;
}

// 누르고 있던 키를 전부 "뗐음"으로 바꿔요.
void InputState::release_all() {
    for (std::size_t i = 0; i < kKeyCount; ++i) {
        if (held_[i]) {
            released_[i] = true;
        }
        held_[i] = false;
    }
}

// 아래 세 함수는 모두 UI가 키보드를 쓰고 있으면 무조건 false를 돌려줘요.
bool InputState::held(Key key) const {
    return !ui_capture_ && key != Key::Count && held_[index(key)];
}

bool InputState::pressed(Key key) const {
    return !ui_capture_ && key != Key::Count && pressed_[index(key)];
}

bool InputState::released(Key key) const {
    return !ui_capture_ && key != Key::Count && released_[index(key)];
}

// 이번 장에 새로 누른 키를 목록 앞에서부터 찾아요. UI가 키보드를 쓰고 있으면 없는 것으로 봐요.
Key InputState::first_pressed() const {
    if (ui_capture_) return Key::Unknown;
    for (std::size_t i = 1; i < kKeyCount; ++i) {  // 0번은 Unknown이라 건너뛰어요
        if (pressed_[i]) return static_cast<Key>(i);
    }
    return Key::Unknown;
}

}  // namespace wind::engine
