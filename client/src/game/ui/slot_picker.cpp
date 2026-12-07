// 이 파일은 무엇을 하나요?
// 슬롯 고르기 화면의 실제 동작이에요 (slot_picker.hpp 설명 참고).

#include "game/ui/slot_picker.hpp"

namespace wind::game {
namespace {

using State = SlotSummary::State;

// 처음 커서: 이어하기는 가장 최근에 저장한 슬롯, 새 게임은 첫 빈 슬롯 (없으면 1번)
std::size_t first_cursor(SlotPicker::Purpose purpose, const std::array<SlotSummary, 3>& slots) {
    std::size_t best = 0;
    bool found = false;
    for (std::size_t i = 0; i < slots.size(); ++i) {
        if (purpose == SlotPicker::Purpose::NewGame) {
            if (slots[i].state == State::Empty) return i;
            continue;
        }
        if (slots[i].state == State::Empty || slots[i].state == State::TooNew) continue;
        if (!found || slots[i].saved_at > slots[best].saved_at) {
            best = i;
            found = true;
        }
    }
    return best;
}

}  // namespace

SlotPicker::SlotPicker(Purpose purpose, const std::array<SlotSummary, 3>& slots)
    : purpose_(purpose), slots_(slots), cursor_(first_cursor(purpose, slots)) {}

bool SlotPicker::selectable(std::size_t row) const {
    const State state = slots_.at(row).state;
    if (state == State::TooNew) return false;  // 둘 다 안 돼요 (읽지도 덮어쓰지도 못해요)
    return purpose_ == Purpose::NewGame || state != State::Empty;
}

SlotPicker::Result SlotPicker::handle(MenuInput input) {
    // 1) "덮어쓸까요?"를 묻는 중: Enter = 덮어쓰기, Esc = 그만두기, 나머지는 무시
    if (confirming_) {
        if (input == MenuInput::Confirm) {
            confirming_ = false;
            return {Result::Kind::Chosen, slots_[cursor_].slot};
        }
        if (input == MenuInput::Back) confirming_ = false;
        return {};
    }
    // 2) 슬롯 고르기
    const std::size_t count = slots_.size();
    switch (input) {
        case MenuInput::Up: cursor_ = (cursor_ + count - 1) % count; return {};
        case MenuInput::Down: cursor_ = (cursor_ + 1) % count; return {};
        case MenuInput::Confirm: return choose();
        case MenuInput::Back: return {Result::Kind::Cancel, 0};
        case MenuInput::Left:
        case MenuInput::Right: return {};
    }
    return {};
}

SlotPicker::Result SlotPicker::choose() {
    if (!selectable(cursor_)) {
        ++denied_;
        return {Result::Kind::Denied, 0};
    }
    // 새 게임인데 이미 저장(또는 손상된 파일)이 있으면 한 번 더 물어요
    if (purpose_ == Purpose::NewGame && slots_[cursor_].state != State::Empty) {
        confirming_ = true;
        return {};
    }
    return {Result::Kind::Chosen, slots_[cursor_].slot};
}

}  // namespace wind::game
