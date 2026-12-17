// 이 파일은 무엇을 하나요?
// 퀘스트 목록을 한 칸씩 확인하며 읽는 곳이에요.

#include "wind/content/quest_loader.hpp"

#include "wind/content/content_path.hpp"
#include "wind/content/json_file.hpp"
#include "wind/content/json_reader.hpp"

#include <optional>
#include <set>
#include <utility>

namespace wind::content {
namespace {

constexpr std::size_t kMaxIdLength = 64;
constexpr std::size_t kMaxNameLength = 48;      // 바이트 (한글 16자)
constexpr std::size_t kMaxSummaryLength = 256;  // 한글 약 80자
constexpr std::size_t kMaxRewardItems = 4;
constexpr std::int64_t kMaxRewardRunes = 1'000'000;

std::optional<quest::QuestKind> kind_from(std::string_view text) {
    if (text == "defeat") return quest::QuestKind::Defeat;
    if (text == "collect") return quest::QuestKind::Collect;
    if (text == "talk") return quest::QuestKind::Talk;
    if (text == "visit") return quest::QuestKind::Visit;
    return std::nullopt;
}

// 목표들. 대화와 방문은 한 번이면 되니 count를 적을 수 없어요
void read_targets(JsonReader& reader, quest::QuestData& quest) {
    const auto* list = reader.array("targets", kMaxQuestTargets);
    if (list == nullptr) return;
    if (list->empty()) reader.error(reader.field_path("targets"), "a quest needs at least one target");
    const bool counted = quest.kind == quest::QuestKind::Defeat || quest.kind == quest::QuestKind::Collect;
    std::set<std::string> seen;
    for (std::size_t i = 0; i < list->size(); ++i) {
        JsonReader item((*list)[i], reader.file(), reader.index_path("targets", i), reader.errors());
        if (!item.valid()) continue;
        // 방문은 맵 파일 위치라서 콘텐츠 폴더 안인지도 봐요
        auto id = quest.kind == quest::QuestKind::Visit ? item.content_path("id") : item.string("id", kMaxIdLength);
        auto label = item.string("label", kMaxNameLength);
        std::optional<std::int64_t> count = 1;
        if (counted) {
            count = item.integer("count", 1, kMaxQuestCount);
        } else if (item.has("count")) {
            item.error(item.field_path("count"), "talk and visit targets have no count");
        }
        if (!id || !label || !count) continue;
        if (!seen.insert(*id).second) item.error(item.field_path("id"), "target listed twice: " + *id);
        quest.targets.push_back({std::move(*id), std::move(*label), static_cast<std::int32_t>(*count)});
    }
}

// 보상: 룬과 아이템 중 적어도 하나
void read_reward(JsonReader& reader, quest::QuestData& quest) {
    const auto* object = reader.object("reward");
    if (object == nullptr) return;
    JsonReader reward(*object, reader.file(), reader.field_path("reward"), reader.errors());
    if (reward.has("runes")) quest.reward.runes = reward.integer("runes", 0, kMaxRewardRunes).value_or(0);
    const auto* list = reward.has("items") ? reward.array("items", kMaxRewardItems) : nullptr;
    for (std::size_t i = 0; list != nullptr && i < list->size(); ++i) {
        JsonReader item((*list)[i], reader.file(), reward.index_path("items", i), reader.errors());
        if (!item.valid()) continue;
        auto id = item.string("item", kMaxIdLength);
        const auto count = item.integer("count", 1, kMaxQuestCount);
        if (id && count) quest.reward.items.push_back({std::move(*id), static_cast<std::int32_t>(*count)});
    }
    if (quest.reward.runes == 0 && (list == nullptr || list->empty())) {
        reader.error(reader.field_path("reward"), "needs runes or items");
    }
}

}  // namespace

LoadResult<quest::QuestCatalog> parse_quest_catalog(const nlohmann::json& document, const std::string& file) {
    ErrorList errors;
    JsonReader reader(document, file, "", errors);
    if (!reader.valid() || !reader.schema_version(kQuestSchemaVersion)) {
        if (errors.empty()) errors.add(file, "", "expected a JSON object");
        return {std::nullopt, errors.take()};
    }
    quest::QuestCatalog catalog;
    const auto* list = reader.array("quests", kMaxQuests);
    for (std::size_t i = 0; list != nullptr && i < list->size() && !errors.full(); ++i) {
        JsonReader item((*list)[i], file, reader.index_path("quests", i), errors);
        if (!item.valid()) continue;
        quest::QuestData quest;
        if (auto id = item.string("id", kMaxIdLength)) quest.id = std::move(*id);
        if (auto name = item.string("name", kMaxNameLength)) quest.name = std::move(*name);
        if (auto summary = item.string("summary", kMaxSummaryLength)) quest.summary = std::move(*summary);
        if (item.has("after")) {
            quest.after = item.string("after", kMaxIdLength).value_or("");
            if (!quest.after.empty() && catalog.find(quest.after) == nullptr) {
                item.error(item.field_path("after"), "must name a quest listed earlier: " + quest.after);
            }
        }
        const auto kind_text = item.string("kind", kMaxIdLength);
        const auto kind = kind_text ? kind_from(*kind_text) : std::nullopt;
        if (kind_text && !kind) item.error(item.field_path("kind"), "unknown quest kind: " + *kind_text);
        if (!kind) continue;  // 종류를 모르면 목표를 읽을 수 없어요
        quest.kind = *kind;
        read_targets(item, quest);
        read_reward(item, quest);
        const std::string id = quest.id;
        if (!id.empty() && !catalog.add(std::move(quest))) item.error(item.field_path("id"), "duplicate quest id: " + id);
    }
    if (!errors.empty()) return {std::nullopt, errors.take()};
    return {std::move(catalog), {}};
}

LoadResult<quest::QuestCatalog> load_quest_catalog(const std::filesystem::path& content_root) {
    ErrorList errors;
    const std::string name(kQuestCatalogPath);
    const auto document = read_json_file(content_root / kQuestCatalogPath, name, errors);
    if (!document) return {std::nullopt, errors.take()};
    return parse_quest_catalog(*document, name);
}

}  // namespace wind::content
