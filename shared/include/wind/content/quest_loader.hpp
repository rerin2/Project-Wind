#pragma once

// 이 파일은 무엇을 하나요?
// 퀘스트 목록 파일(content/quests/catalog.json)을 읽어요. (명세 11.2, 14.4, 18c)
// 모양과 범위를 확인해요: 같은 id 없음, 목표 1~4개, 보상이 있음, "after"는 파일에서 앞에 적힌 퀘스트
// (그래서 서로가 서로를 기다리는 일이 생길 수 없어요).
// 몬스터·아이템·주민·맵이 진짜 있는지는 콘텐츠 검사 도구가 봐요.

#include "wind/content/load_result.hpp"
#include "wind/quest/quest_catalog.hpp"

#include <nlohmann/json.hpp>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace wind::content {

inline constexpr std::int64_t kQuestSchemaVersion = 1;
inline constexpr std::string_view kQuestCatalogPath = "quests/catalog.json";
inline constexpr std::size_t kMaxQuests = 256;
inline constexpr std::size_t kMaxQuestTargets = 4;
inline constexpr std::int64_t kMaxQuestCount = 999;  // 목표 하나의 개수 상한

[[nodiscard]] LoadResult<quest::QuestCatalog> parse_quest_catalog(const nlohmann::json& document, const std::string& file);
[[nodiscard]] LoadResult<quest::QuestCatalog> load_quest_catalog(const std::filesystem::path& content_root);

}  // namespace wind::content
