#pragma once

// 이 파일은 무엇을 하나요?
// 새 게임 이름 입력 화면의 "생각하는 부분"이에요. (명세 8.1, 13.1, 17a) 그리기는 app 층이 해요.
// - 키보드(한글 입력기 포함)로 들어온 글자를 이름 규칙대로 붙여요: 최대 12글자, 제어 문자는 버림.
// - Backspace는 한 글자(한글이면 한 음절)씩 지워요. 조합 중인 글자는 입력기가 지워요.
// - Enter: 앞뒤 공백을 자른 이름으로 확정해요. 비어 있으면 기본 이름 "나비" (개발자와 정함).
// - Esc: 슬롯 고르기로 돌아가요.
// 조합 중인 글자(예: "ㄴ")가 있으면 Enter·Backspace·Esc는 입력기 몫이라 무시해요.

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace wind::game {

class NameEntry {
public:
    struct Result {
        enum class Kind : std::uint8_t { None, Done, Cancel };
        Kind kind = Kind::None;
        std::string name;  // Done일 때 확정된 이름
    };

    // 한 장에 들어온 입력을 처리해요.
    // typed: 확정된 글자, composing: 지금 조합 중인 글자가 있나, backspaces: Backspace 횟수,
    // confirm/back: Enter/Esc를 눌렀나
    Result handle(std::string_view typed, bool composing, int backspaces, bool confirm, bool back);

    [[nodiscard]] const std::string& text() const { return text_; }
    // 지금 글자 수 (화면에 "3/12"처럼)
    [[nodiscard]] std::size_t length() const;
    // 가득 차서 버린 글자가 있었던 횟수 (그리는 쪽이 칸을 흔들어요)
    [[nodiscard]] unsigned refused_count() const { return refused_; }

private:
    std::string text_;
    unsigned refused_ = 0;
};

}  // namespace wind::game
