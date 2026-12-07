#pragma once

// 이 파일은 무엇을 하나요?
// 키마다 두 가지 이름을 붙이는 "키 이름표"예요. (17b)
// - id: 파일과 실행 옵션에 쓰는 소문자 이름 ("a", "1", "up", "space"). settings.json, --press가 써요.
// - label: 화면에 보여 줄 이름 ("A", "1", "↑", "Space"). 키 설정 화면과 디버그 화면이 써요.
// 표 하나로 두 이름과 거꾸로 찾기(id → 키)를 함께 다뤄서, 이름이 서로 어긋나지 않아요.

#include "engine/input/input_state.hpp"

#include <optional>
#include <string_view>

namespace wind::engine {

// 파일·실행 옵션용 이름 (Unknown·Count는 빈 글자)
[[nodiscard]] std::string_view key_id(Key key);
// 화면에 보일 이름 (Unknown·Count는 "?")
[[nodiscard]] std::string_view key_label(Key key);
// id → 키. 모르는 이름이면 nullopt (대문자는 받지 않아요: 파일은 늘 소문자로 써요)
[[nodiscard]] std::optional<Key> key_from_id(std::string_view id);

}  // namespace wind::engine
