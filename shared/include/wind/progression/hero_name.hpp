#pragma once

// 이 파일은 무엇을 하나요?
// 주인공 이름 규칙이에요. (명세 8.1: 길이 1~12자, 표시할 수 있는 글자만, 17a)
// 새 게임 이름 입력 화면과 저장 파일 읽기가 같은 규칙을 써요.
// "글자 수"는 바이트가 아니라 UTF-8 글자(코드 포인트) 수예요. "나비"는 2글자, 6바이트.

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace wind::progression {

// 이름 글자 수 상한 (명세 8.1)
inline constexpr std::size_t kMaxHeroNameChars = 12;
// 이름을 비워 두고 확인하면 쓰는 이름, 옛 저장(버전 1)을 올릴 때도 이 이름 (17a, 개발자와 정함)
inline constexpr std::string_view kDefaultHeroName = "나비";

// 올바른 UTF-8이면 글자 수, 아니면 nullopt (모자란 바이트·남는 바이트·너무 긴 표현·서로게이트 거부)
[[nodiscard]] std::optional<std::size_t> utf8_length(std::string_view text);

// 이름에 넣을 수 있는 글자인가요? 제어 문자(줄바꿈·탭 등)와 보이지 않는 줄 나눔 글자는 안 돼요
[[nodiscard]] bool is_name_char(char32_t code);

// 올바른 이름인가요? 올바른 UTF-8, 1~12글자, 모든 글자가 is_name_char, 앞뒤 공백 없음
[[nodiscard]] bool is_valid_hero_name(std::string_view name);

// 입력한 이름을 다듬어요: 앞뒤 공백을 잘라요. 남은 것이 비면 기본 이름을 돌려줘요
[[nodiscard]] std::string finish_hero_name(std::string_view typed);

// 이름 입력 중: typed(키보드로 막 들어온 글자)를 name 끝에 한 글자씩 붙여요.
// 이름에 못 쓰는 글자·틀린 UTF-8은 버리고, 12글자가 차면 나머지도 버려요. 버린 글자 수를 돌려줘요
std::size_t append_name_text(std::string& name, std::string_view typed);

// 이름 입력 중: 마지막 한 글자(한글이면 3바이트)를 지워요. 비어 있으면 false
bool erase_last_name_char(std::string& name);

}  // namespace wind::progression
