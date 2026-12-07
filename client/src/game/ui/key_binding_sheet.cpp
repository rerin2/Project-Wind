// 이 파일은 무엇을 하나요?
// 키 설정 표: 칸 옮기기, 키 기다리기·넣기·비우기. (17b)

#include "game/ui/key_binding_sheet.hpp"

namespace wind::game {

bool KeyBindingSheet::handle(SettingsInput input, KeyBindingSet& keys) {
    if (waiting_) return false;  // 기다리는 중에는 capture만 받아요
    switch (input) {
        case SettingsInput::Up: row_ = (row_ + kRebindableCount - 1) % kRebindableCount; break;  // 맨 위에서 맨 아래로
        case SettingsInput::Down: row_ = (row_ + 1) % kRebindableCount; break;
        case SettingsInput::Left:
            if (slot_ > 0) --slot_;  // 칸은 돌지 않아요 (세 칸뿐이라 끝이 보여요)
            break;
        case SettingsInput::Right:
            if (slot_ + 1 < kKeysPerAction) ++slot_;
            break;
        case SettingsInput::Confirm: waiting_ = true; break;
        case SettingsInput::Clear: keys.clear(row_, slot_); break;
        case SettingsInput::Back: return true;
    }
    return false;
}

void KeyBindingSheet::capture(engine::Key key, KeyBindingSet& keys) {
    if (!waiting_ || key == engine::Key::Unknown) return;
    if (key == engine::Key::Escape) {  // 그만두기 (칸은 그대로)
        waiting_ = false;
        return;
    }
    if (key == engine::Key::Backspace) {  // 비우기
        keys.clear(row_, slot_);
        waiting_ = false;
        return;
    }
    switch (keys.assign(row_, slot_, key)) {
        case KeyBindingSet::Assign::Placed: waiting_ = false; break;
        case KeyBindingSet::Assign::Swapped:
            ++swapped_;
            waiting_ = false;
            break;
        case KeyBindingSet::Assign::Reserved:
        case KeyBindingSet::Assign::Invalid: ++refused_; break;  // 계속 기다려요
    }
}

void KeyBindingSheet::reset() {
    row_ = 0;
    slot_ = 0;
    waiting_ = false;
}

}  // namespace wind::game
