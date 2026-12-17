// 이 파일은 무엇을 하나요?
// NPC 설명 파일을 한 칸씩 확인하며 읽는 곳이에요.

#include "wind/content/npc_loader.hpp"

#include "wind/content/body_readers.hpp"
#include "wind/content/content_path.hpp"
#include "wind/content/json_file.hpp"
#include "wind/content/json_reader.hpp"

#include <optional>
#include <utility>

namespace wind::content {
namespace {

constexpr std::size_t kMaxIdLength = 64;    // id 글자 수 상한 (바이트)
constexpr std::size_t kMaxNameLength = 48;  // 이름 상한 (바이트, 한글 16자: 대화창 이름표에 들어가는 만큼)

}  // namespace

LoadResult<story::NpcData> parse_npc(const nlohmann::json& document, const std::string& file) {
    ErrorList errors;
    JsonReader reader(document, file, "", errors);
    if (!reader.valid() || !reader.schema_version(kNpcSchemaVersion)) {
        if (errors.empty()) errors.add(file, "", "expected a JSON object");
        return {std::nullopt, errors.take()};
    }
    auto id = reader.string("id", kMaxIdLength);
    auto name = reader.string("name", kMaxNameLength);
    auto sprite = read_sprite_strip(reader);           // 서 있는 그림
    auto portrait = reader.content_path("portrait");   // 얼굴 그림 (콘텐츠 폴더 안)
    auto dialogue = reader.content_path("dialogue");   // 대화 파일 (콘텐츠 폴더 안)
    std::optional<std::string> shop = std::string{};   // 상점 파일은 선택이에요 (18b)
    if (reader.has("shop")) shop = reader.content_path("shop");
    if (!id || !name || !sprite || !portrait || !dialogue || !shop || !errors.empty()) {
        if (errors.empty()) errors.add(file, "", "npc is incomplete");
        return {std::nullopt, errors.take()};
    }
    return {story::NpcData{std::move(*id), std::move(*name), std::move(*sprite), std::move(*portrait),
                           std::move(*dialogue), std::move(*shop)},
            {}};
}

LoadResult<story::NpcData> load_npc_file(const std::filesystem::path& content_root, std::string_view path) {
    ErrorList errors;
    const std::string name(path);
    const auto file = resolve_content_path(content_root, path);  // 콘텐츠 폴더 안인지 문지기 검사
    if (!file) {
        errors.add(name, "", "path must stay inside the content folder");
        return {std::nullopt, errors.take()};
    }
    const auto document = read_json_file(*file, name, errors);
    if (!document) return {std::nullopt, errors.take()};
    return parse_npc(*document, name);
}

}  // namespace wind::content
