// 이 파일은 무엇을 하나요?
// 주인공 이름 규칙의 실제 계산이에요 (hero_name.hpp 설명 참고).

#include "wind/progression/hero_name.hpp"

#include <algorithm>
#include <cstdint>

namespace wind::progression {
namespace {

// UTF-8 글자 하나를 읽어요. 성공하면 글자 번호를 code에, 쓴 바이트 수를 돌려줘요. 틀리면 0
std::size_t decode_one(std::string_view text, std::size_t pos, char32_t& code) {
    const auto lead = static_cast<std::uint8_t>(text[pos]);
    std::size_t length = 0;
    char32_t min_code = 0;  // 이 길이로 써야만 하는 가장 작은 값 (더 짧게 쓸 수 있으면 "너무 긴 표현")
    if (lead < 0x80) {
        code = lead;  // 1바이트: 영문·숫자
        return 1;
    }
    if ((lead & 0xE0) == 0xC0) {
        length = 2;
        code = lead & 0x1F;
        min_code = 0x80;
    } else if ((lead & 0xF0) == 0xE0) {
        length = 3;  // 한글은 3바이트
        code = lead & 0x0F;
        min_code = 0x800;
    } else if ((lead & 0xF8) == 0xF0) {
        length = 4;
        code = lead & 0x07;
        min_code = 0x10000;
    } else {
        return 0;  // 이어지는 바이트로 시작하거나 쓰지 않는 바이트
    }
    if (pos + length > text.size()) return 0;  // 바이트가 모자라요
    for (std::size_t i = 1; i < length; ++i) {
        const auto next = static_cast<std::uint8_t>(text[pos + i]);
        if ((next & 0xC0) != 0x80) return 0;  // 이어지는 바이트(10xxxxxx)여야 해요
        code = (code << 6) | (next & 0x3F);
    }
    if (code < min_code || code > 0x10FFFF) return 0;      // 너무 긴 표현, 범위 밖
    if (code >= 0xD800 && code <= 0xDFFF) return 0;        // 서로게이트(UTF-16 전용 번호)
    return length;
}

// 공백 글자인가요? (앞뒤 자르기용: 보통 공백과 전각 공백)
bool is_space(char32_t code) {
    return code == U' ' || code == U'　';
}

}  // namespace

std::optional<std::size_t> utf8_length(std::string_view text) {
    std::size_t count = 0;
    for (std::size_t pos = 0; pos < text.size();) {
        char32_t code = 0;
        const std::size_t used = decode_one(text, pos, code);
        if (used == 0) return std::nullopt;
        pos += used;
        ++count;
    }
    return count;
}

bool is_name_char(char32_t code) {
    if (code < 0x20 || code == 0x7F) return false;             // C0 제어 문자, DEL
    if (code >= 0x80 && code <= 0x9F) return false;            // C1 제어 문자
    if (code == 0x2028 || code == 0x2029) return false;        // 줄·문단 나눔
    if (code >= 0x200B && code <= 0x200F) return false;        // 폭 없는 글자·방향 표시
    if (code >= 0x202A && code <= 0x202E) return false;        // 방향 바꾸기 (글이 뒤집혀 보이는 장난 막기)
    if (code == 0xFEFF) return false;                          // BOM
    return true;
}

bool is_valid_hero_name(std::string_view name) {
    const auto length = utf8_length(name);
    if (!length || *length == 0 || *length > kMaxHeroNameChars) return false;
    char32_t first = 0;
    char32_t last = 0;
    for (std::size_t pos = 0, index = 0; pos < name.size(); ++index) {
        char32_t code = 0;
        pos += decode_one(name, pos, code);  // 위에서 올바른 UTF-8임을 확인했어요
        if (!is_name_char(code)) return false;
        if (index == 0) first = code;
        last = code;
    }
    return !is_space(first) && !is_space(last);  // 앞뒤 공백은 안 돼요 (공백만 있는 이름도)
}

std::size_t append_name_text(std::string& name, std::string_view typed) {
    std::size_t count = utf8_length(name).value_or(kMaxHeroNameChars);  // 지금 글자 수 (틀렸으면 가득 찬 셈)
    std::size_t dropped = 0;
    for (std::size_t pos = 0; pos < typed.size();) {
        char32_t code = 0;
        std::size_t used = decode_one(typed, pos, code);
        if (used == 0) {
            ++dropped;  // 틀린 바이트 하나를 버리고 다음 바이트부터 다시 읽어요
            ++pos;
            continue;
        }
        if (is_name_char(code) && count < kMaxHeroNameChars) {
            name.append(typed.substr(pos, used));
            ++count;
        } else {
            ++dropped;
        }
        pos += used;
    }
    return dropped;
}

bool erase_last_name_char(std::string& name) {
    if (name.empty()) return false;
    // 끝에서부터 이어지는 바이트(10xxxxxx)를 건너뛰어 글자의 첫 바이트를 찾아요
    std::size_t start = name.size() - 1;
    while (start > 0 && (static_cast<std::uint8_t>(name[start]) & 0xC0) == 0x80) --start;
    name.erase(start);
    return true;
}

std::string finish_hero_name(std::string_view typed) {
    // 글자 단위로 앞뒤 공백 위치를 찾아요 (틀린 UTF-8이면 기본 이름)
    std::size_t begin = typed.size();  // 공백이 아닌 첫 글자의 바이트 위치
    std::size_t end = 0;               // 공백이 아닌 마지막 글자 바로 뒤
    for (std::size_t pos = 0; pos < typed.size();) {
        char32_t code = 0;
        const std::size_t used = decode_one(typed, pos, code);
        if (used == 0) return std::string(kDefaultHeroName);
        if (!is_space(code)) {
            begin = std::min(begin, pos);
            end = pos + used;
        }
        pos += used;
    }
    if (begin >= end) return std::string(kDefaultHeroName);  // 비었거나 공백뿐
    std::string name(typed.substr(begin, end - begin));
    return is_valid_hero_name(name) ? name : std::string(kDefaultHeroName);
}

}  // namespace wind::progression
