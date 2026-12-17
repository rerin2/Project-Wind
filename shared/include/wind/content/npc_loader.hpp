#pragma once

// 이 파일은 무엇을 하나요?
// NPC 설명 파일(content/npcs/*.json)을 읽고 숙제 검사를 하는 도우미예요. (명세 11.1, 18a)
//   { "schema_version": 1, "id": "moka", "name": "모카",
//     "sprite": { "image": "npcs/moka.bmp", "frame": [32, 48], "origin": [16, 46] },
//     "portrait": "npcs/moka_face.bmp", "dialogue": "dialogue/moka.json" }
// 대화 파일의 내용 검사는 dialogue_loader가 해요.

#include "wind/content/load_result.hpp"
#include "wind/story/npc_data.hpp"

#include <nlohmann/json.hpp>

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace wind::content {

inline constexpr std::int64_t kNpcSchemaVersion = 1;

[[nodiscard]] LoadResult<story::NpcData> parse_npc(const nlohmann::json& document, const std::string& file);

[[nodiscard]] LoadResult<story::NpcData> load_npc_file(const std::filesystem::path& content_root,
                                                       std::string_view path);

}  // namespace wind::content
