#pragma once

// 이 파일은 무엇을 하나요?
// 대화 파일(content/dialogue/*.json)을 읽고 숙제 검사를 하는 도우미예요. (명세 11.1, 14.4, 18a)
//   { "schema_version": 1, "id": "moka", "start": "hello",
//     "nodes": [
//       { "id": "hello", "text": "어서 와요!", "next": "ask" },
//       { "id": "ask", "text": "뭐가 궁금해요?",
//         "choices": [ { "text": "마을은 어때요?", "next": "town" }, { "text": "다음에 올게요." } ] },
//       { "id": "town", "text": "조용하고 좋아요." } ] }
// 이런 대본은 거절해요: 마디 이름이 겹침, 없는 마디로 이어짐, 아무도 안 가는 마디,
//   next와 choices를 같이 씀, 선택지가 1개뿐, 빙빙 돌기만 하고 끝낼 수 없는 마디.

#include "wind/content/load_result.hpp"
#include "wind/story/dialogue.hpp"

#include <nlohmann/json.hpp>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace wind::content {

inline constexpr std::int64_t kDialogueSchemaVersion = 1;
inline constexpr std::size_t kMaxDialogueNodes = 128;       // 마디 수 상한
inline constexpr std::size_t kMinDialogueChoices = 2;       // 선택지는 2개부터 (1개면 next를 쓰면 돼요)
inline constexpr std::size_t kMaxDialogueChoices = 4;       // 대화창 위에 쌓을 수 있는 만큼 (한 번에 보이는 수)
inline constexpr std::size_t kMaxListedChoices = 12;        // 조건 있는 것까지 적을 수 있는 수 (18c)
inline constexpr std::size_t kMaxDialogueStarts = 32;       // 퀘스트 상태에 따른 시작 수 (18c)
inline constexpr std::size_t kMaxDialogueTextBytes = 300;   // 말 길이 (바이트, 한글 100자: 대화창 세 줄)
inline constexpr std::size_t kMaxDialogueChoiceBytes = 72;  // 선택지 길이 (바이트, 한글 24자)

[[nodiscard]] LoadResult<story::Dialogue> parse_dialogue(const nlohmann::json& document, const std::string& file);

[[nodiscard]] LoadResult<story::Dialogue> load_dialogue_file(const std::filesystem::path& content_root,
                                                             std::string_view path);

}  // namespace wind::content
