// 이 파일은 무엇을 하나요?
// 이름 바꿈 표를 한 줄씩 확인하며 읽는 곳이에요.

#include "wind/save/save_alias_loader.hpp"

#include "wind/content/content_path.hpp"
#include "wind/content/json_file.hpp"
#include "wind/content/json_reader.hpp"
#include "wind/save/save_fields.hpp"

#include <system_error>
#include <utility>

namespace wind::save {
namespace {

// 이름으로 쓸 수 있나: 1~64바이트. 맵이면 콘텐츠 폴더 안의 정리된 위치여야 해요
bool good_name(const std::string& name, bool is_path) {
    if (is_path) return content::normalize_content_path(name) == name;
    return !name.empty() && name.size() <= kMaxIdLength;
}

// 표 하나 읽기. 없으면 빈 표예요
SaveAliases::Table read_table(content::JsonReader& reader, std::string_view key, bool is_path) {
    SaveAliases::Table table;
    if (!reader.has(key)) return table;
    const auto* object = reader.object(key);
    if (object == nullptr) return table;
    const std::string base = reader.field_path(key) + ".";
    if (object->size() > kMaxAliases) {
        reader.error(reader.field_path(key), "too many names");
        return table;
    }
    for (const auto& [old_name, value] : object->items()) {
        if (!good_name(old_name, is_path)) {
            reader.error(base + old_name, "bad old name");
        } else if (value.is_null()) {
            table.emplace(old_name, std::nullopt);  // 일부러 없앤 것
        } else if (!value.is_string() || !good_name(value.get<std::string>(), is_path)) {
            reader.error(base + old_name, "expected a new name or null");
        } else {
            table.emplace(old_name, value.get<std::string>());
        }
    }
    for (const auto& [old_name, next] : table) {  // 새 이름이 또 바뀌는 이름이면 안 돼요
        if (next && table.contains(*next)) reader.error(base + old_name, *next + " is renamed too; write its final name");
    }
    return table;
}

}  // namespace

content::LoadResult<SaveAliases> parse_save_aliases(const nlohmann::json& document, const std::string& file) {
    content::ErrorList errors;
    content::JsonReader reader(document, file, "", errors);
    SaveAliases aliases;
    if (reader.valid() && reader.schema_version(kSaveAliasesSchemaVersion)) {
        aliases.items = read_table(reader, "items", false);
        aliases.spells = read_table(reader, "spells", false);
        aliases.cushions = read_table(reader, "cushions", false);
        aliases.quests = read_table(reader, "quests", false);
        aliases.maps = read_table(reader, "maps", true);
    } else if (errors.empty()) {
        errors.add(file, "", "expected a JSON object");
    }
    if (!errors.empty()) return {std::nullopt, errors.take()};
    return {std::move(aliases), {}};
}

content::LoadResult<SaveAliases> load_save_aliases(const std::filesystem::path& content_root) {
    const std::filesystem::path path = content_root / kSaveAliasesPath;
    std::error_code error;
    if (!std::filesystem::exists(path, error) && !error) return {SaveAliases{}, {}};
    content::ErrorList errors;
    const auto document = content::read_json_file(path, std::string(kSaveAliasesPath), errors);
    if (!document) return {std::nullopt, errors.take()};
    return parse_save_aliases(*document, std::string(kSaveAliasesPath));
}

}  // namespace wind::save
