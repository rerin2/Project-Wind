// 이 파일은 무엇을 하나요?
// 이름 입력의 실제 동작이에요 (name_entry.hpp 설명 참고). 글자 규칙은 shared의 hero_name이 정해요.

#include "game/ui/name_entry.hpp"

#include "wind/progression/hero_name.hpp"

namespace wind::game {

NameEntry::Result NameEntry::handle(std::string_view typed, bool composing, int backspaces, bool confirm,
                                    bool back) {
    // 1) 확정된 글자 붙이기 (한 글자라도 버렸으면 흔들기)
    if (!typed.empty() && progression::append_name_text(text_, typed) > 0) ++refused_;
    // 2) 조합 중이면 나머지 키는 입력기 몫이에요 (Enter는 조합을 확정, Backspace는 자모를 지움)
    if (composing) return {};
    for (int i = 0; i < backspaces; ++i) {
        if (!progression::erase_last_name_char(text_)) break;  // 다 지웠으면 그만
    }
    if (confirm) return {Result::Kind::Done, progression::finish_hero_name(text_)};
    if (back) return {Result::Kind::Cancel, {}};
    return {};
}

std::size_t NameEntry::length() const {
    return progression::utf8_length(text_).value_or(0);
}

}  // namespace wind::game
