#pragma once

// 이 파일은 무엇을 하나요?
// 소리 id 규칙 하나를 여러 곳이 같이 써요. (17c 소리 목록, 17d 공격·타일·맵)
// 소리 id는 영어 소문자·숫자·밑줄만, 32글자까지예요. 예: "swing", "step_grass", "meadow"
// 게임 데이터는 소리 파일 위치 대신 이 id를 적고, 실제 파일은 content/audio/sounds.json이 정해요.
// 여기서는 모양만 봐요. 목록에 정말 있는지는 소리 담당이 켤 때 보고, 없으면 한 번 경고하고 조용히 넘어가요.

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace wind::content {

class JsonReader;

inline constexpr std::size_t kMaxSoundIdLength = 32;

// id 모양이 맞나요? (빈 글자, 너무 긴 글자, 대문자·빈칸·점은 안 돼요)
[[nodiscard]] bool is_valid_sound_id(std::string_view id);

// 없어도 되는 소리 id 칸을 읽어요. 칸이 없으면 빈손, 있는데 틀리면 공책에 적고 빈손이에요.
[[nodiscard]] std::optional<std::string> read_optional_sound_id(JsonReader& reader, std::string_view key);

}  // namespace wind::content
