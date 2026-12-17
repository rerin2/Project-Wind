// 이 파일은 무엇을 하나요?
// 상점 파일을 한 칸씩 확인하며 읽는 곳이에요.

#include "wind/content/shop_loader.hpp"

#include "wind/content/content_path.hpp"
#include "wind/content/json_file.hpp"
#include "wind/content/json_reader.hpp"

#include <optional>
#include <set>
#include <utility>

namespace wind::content {
namespace {

constexpr std::size_t kMaxIdLength = 64;
constexpr std::size_t kMaxTitleLength = 48;  // 바이트 (한글 16자: 상점 창 제목 자리)

// 상품 하나: "item" 또는 "spell" 중 꼭 하나. 마술이면 값도 있어야 해요
std::optional<shop::StockEntry> read_entry(JsonReader& reader) {
    if (!reader.valid()) return std::nullopt;
    const bool spell = reader.has("spell");
    if (spell == reader.has("item")) {
        reader.error(reader.field_path("item"), "needs exactly one of \"item\" or \"spell\"");
        return std::nullopt;
    }
    auto id = reader.string(spell ? "spell" : "item", kMaxIdLength);
    if (!id) return std::nullopt;
    if (!spell) {
        if (reader.has("price")) {
            reader.error(reader.field_path("price"), "item prices come from the item catalog");
            return std::nullopt;
        }
        return shop::StockEntry{shop::StockKind::Item, std::move(*id), 0};
    }
    const auto price = reader.integer("price", 1, kMaxPrice);
    if (!price) return std::nullopt;
    return shop::StockEntry{shop::StockKind::Spell, std::move(*id), *price};
}

}  // namespace

LoadResult<shop::ShopData> parse_shop(const nlohmann::json& document, const std::string& file) {
    ErrorList errors;
    JsonReader reader(document, file, "", errors);
    if (!reader.valid() || !reader.schema_version(kShopSchemaVersion)) {
        if (errors.empty()) errors.add(file, "", "expected a JSON object");
        return {std::nullopt, errors.take()};
    }
    shop::ShopData data;
    if (auto id = reader.string("id", kMaxIdLength)) data.id = std::move(*id);
    if (auto title = reader.string("title", kMaxTitleLength)) data.title = std::move(*title);
    data.sell_percent = static_cast<std::int32_t>(reader.integer("sell_percent", 0, 100).value_or(0));
    const auto* stock = reader.array("stock", kMaxShopStock);
    if (stock != nullptr && stock->empty()) reader.error("stock", "a shop needs at least one thing to sell");
    std::set<std::pair<shop::StockKind, std::string>> seen;
    for (std::size_t i = 0; stock != nullptr && i < stock->size(); ++i) {
        JsonReader item((*stock)[i], file, reader.index_path("stock", i), errors);
        auto entry = read_entry(item);
        if (!entry) continue;  // 이유는 이미 공책에 적혔어요
        if (!seen.emplace(entry->kind, entry->id).second) {
            errors.add(file, reader.index_path("stock", i), "listed twice: " + entry->id);
        }
        data.stock.push_back(std::move(*entry));
    }
    if (!errors.empty()) return {std::nullopt, errors.take()};
    return {std::move(data), {}};
}

LoadResult<shop::ShopData> load_shop_file(const std::filesystem::path& content_root, std::string_view path) {
    ErrorList errors;
    const std::string name(path);
    const auto file = resolve_content_path(content_root, path);  // 콘텐츠 폴더 안인지 문지기 검사
    if (!file) {
        errors.add(name, "", "path must stay inside the content folder");
        return {std::nullopt, errors.take()};
    }
    const auto document = read_json_file(*file, name, errors);
    if (!document) return {std::nullopt, errors.take()};
    return parse_shop(*document, name);
}

}  // namespace wind::content
