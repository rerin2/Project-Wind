#pragma once

// 이 파일은 무엇을 하나요?
// 이름 바꿈 표(content/save_aliases.json)를 읽고 검사해요.
//   { "schema_version": 1,
//     "items": { "moon_saber": "moon_sabre", "old_junk": null },   옛 이름: 새 이름 (null = 일부러 없앰)
//     "spells": {}, "cushions": {}, "maps": { "maps/old.json": "maps/new.json" } }
// 새 이름이 또 다른 줄의 옛 이름이면 거절해요: 늘 "마지막 이름"을 바로 적어야 해요(빙빙 도는 표도 막혀요).

#include "wind/content/load_result.hpp"
#include "wind/save/save_aliases.hpp"

#include <nlohmann/json.hpp>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace wind::save {

inline constexpr std::string_view kSaveAliasesPath = "save_aliases.json";
inline constexpr std::int64_t kSaveAliasesSchemaVersion = 1;
inline constexpr std::size_t kMaxAliases = 4096;  // 표 하나의 줄 상한

[[nodiscard]] content::LoadResult<SaveAliases> parse_save_aliases(const nlohmann::json& document, const std::string& file);

// 콘텐츠 폴더의 표를 읽어요. 파일이 없으면 빈 표예요(바꾼 이름이 하나도 없다는 뜻).
[[nodiscard]] content::LoadResult<SaveAliases> load_save_aliases(const std::filesystem::path& content_root);

}  // namespace wind::save
