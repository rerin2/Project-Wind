#pragma once

// 이 파일은 무엇을 하나요?
// 타이틀의 슬롯 고르기 화면의 "생각하는 부분"이에요. (명세 13.1, 17a) 그리기는 app 층이 해요.
// 새 게임과 이어하기가 같은 화면을 써요. 슬롯은 세 줄이고 위·아래로 골라요 (끝에서 반대쪽으로).
// - 이어하기: 저장이 있거나 손상된 슬롯만 고를 수 있어요. 빈 슬롯·새 버전 슬롯은 거절(흔들림).
// - 새 게임: 빈 슬롯은 바로 골라져요. 저장이 있는(또는 손상된) 슬롯이면 "덮어쓸까요?"를 한 번 더 물어요
//   (Enter 덮어쓰기 / Esc 그만두기). 새 버전 슬롯은 덮어쓸 수 없어 거절해요.
// - Esc: 묻는 중이면 묻기만 그만두고, 아니면 타이틀 메뉴로 돌아가요.

#include "game/save/slot_summary.hpp"
#include "game/ui/menu_input.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

namespace wind::game {

class SlotPicker {
public:
    enum class Purpose : std::uint8_t { NewGame, Continue };

    struct Result {
        enum class Kind : std::uint8_t {
            None,    // 화면 안에서만 바뀌었어요
            Chosen,  // 이 슬롯으로 시작해요 (slot)
            Denied,  // 고를 수 없는 슬롯이에요 (화면이 흔들려요)
            Cancel,  // 타이틀 메뉴로 돌아가요
        };
        Kind kind = Kind::None;
        int slot = 0;
    };

    SlotPicker(Purpose purpose, const std::array<SlotSummary, 3>& slots);

    [[nodiscard]] Result handle(MenuInput input);

    [[nodiscard]] Purpose purpose() const { return purpose_; }
    [[nodiscard]] std::size_t cursor() const { return cursor_; }
    [[nodiscard]] const std::array<SlotSummary, 3>& slots() const { return slots_; }
    // "덮어쓸까요?"를 묻는 중인가요 (새 게임)
    [[nodiscard]] bool confirming_overwrite() const { return confirming_; }
    // 이 줄을 이 목적으로 고를 수 있나요? (흐리게 그릴지 정해요)
    [[nodiscard]] bool selectable(std::size_t row) const;
    // 거절한 횟수 (그리는 쪽이 바뀐 걸 보고 흔들어요)
    [[nodiscard]] unsigned denied_count() const { return denied_; }

private:
    Result choose();

    Purpose purpose_;
    std::array<SlotSummary, 3> slots_;
    std::size_t cursor_ = 0;
    bool confirming_ = false;
    unsigned denied_ = 0;
};

}  // namespace wind::game
