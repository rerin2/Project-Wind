// 이 파일은 무엇을 하나요?
// 소리 id 모양 검사와, 데이터 파일의 소리 id 칸 읽기예요. (17d)

#include "wind/content/sound_id.hpp"

#include "wind/content/json_reader.hpp"

#include <utility>

namespace wind::content {

// 영어 소문자·숫자·밑줄만, 1~32글자
bool is_valid_sound_id(std::string_view id) {
    if (id.empty() || id.size() > kMaxSoundIdLength) return false;
    for (const char c : id) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
        if (!ok) return false;
    }
    return true;
}

// 칸이 있으면 글자로 읽고 모양을 검사해요
std::optional<std::string> read_optional_sound_id(JsonReader& reader, std::string_view key) {
    if (!reader.has(key)) return std::nullopt;
    auto value = reader.string(key, kMaxSoundIdLength);  // 글자가 아니거나 너무 길면 여기서 공책에 적혀요
    if (!value) return std::nullopt;
    if (!is_valid_sound_id(*value)) {
        reader.error(reader.field_path(key), "sound id: use only a-z, 0-9 and _ (at most 32 characters)");
        return std::nullopt;
    }
    return std::move(*value);
}

}  // namespace wind::content
