// 이 파일은 무엇을 하나요?
// 소리 목록 파일을 한 칸씩 검사하는 곳이에요.
// 꼭 있어야 하는 칸: schema_version. 줄마다 id, file.
// 없어도 되는 칸: sounds, music (없으면 빈 목록), 줄마다 volume(1), 효과음은 max_voices(4), pitch_jitter(0)

#include "engine/audio/sound_catalog_loader.hpp"

#include "wind/content/content_path.hpp"
#include "wind/content/json_file.hpp"
#include "wind/content/json_reader.hpp"

#include <limits>
#include <set>
#include <utility>

namespace wind::engine {
namespace {

using content::JsonReader;

constexpr std::size_t kMaxIdLength = 32;
constexpr std::string_view kWavExtension = ".wav";

// id는 영어 소문자·숫자·밑줄만 (파일·로그·다른 데이터에서 헷갈리지 않게)
bool valid_id(std::string_view id) {
    if (id.empty() || id.size() > kMaxIdLength) return false;
    for (const char c : id) {
        const bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
        if (!ok) return false;
    }
    return true;
}

// 줄 하나에서 id와 file을 읽어요. 둘 다 맞아야 true
bool read_id_and_file(JsonReader& reader, std::string& id, std::string& file) {
    bool ok = true;
    if (auto value = reader.string("id", kMaxIdLength)) {
        if (valid_id(*value)) {
            id = std::move(*value);
        } else {
            reader.error(reader.field_path("id"), "use only a-z, 0-9 and _ (at most 32 characters)");
            ok = false;
        }
    } else {
        ok = false;
    }
    if (auto value = reader.content_path("file")) {  // 콘텐츠 폴더 밖이면 여기서 거절돼요
        if (value->ends_with(kWavExtension)) {
            file = std::move(*value);
        } else {
            reader.error(reader.field_path("file"), "must be a .wav file");
            ok = false;
        }
    } else {
        ok = false;
    }
    return ok;
}

// 없어도 되는 숫자 칸: 있으면 검사해서 읽어요
void optional_volume(JsonReader& reader, float& out) {
    if (!reader.has("volume")) return;
    if (const auto value = reader.number("volume", 0.0, 1.0)) out = static_cast<float>(*value);
}

// 같은 목록에 같은 id가 두 번 있으면 오류 (어느 쪽을 쓸지 모르니까)
void check_unique(JsonReader& reader, std::set<std::string>& seen, const std::string& id, const std::string& path) {
    if (id.empty()) return;
    if (!seen.insert(id).second) reader.error(path, "duplicate id \"" + id + "\"");
}

void read_sounds(JsonReader& root, SoundCatalog& catalog) {
    if (!root.has("sounds")) return;
    const auto* list = root.array("sounds", kMaxSoundDefs);
    if (list == nullptr) return;
    std::set<std::string> seen;
    for (std::size_t i = 0; i < list->size(); ++i) {
        const std::string path = root.index_path("sounds", i);
        JsonReader reader((*list)[i], root.file(), path, root.errors());
        if (!reader.valid()) continue;
        SoundDef def;
        if (!read_id_and_file(reader, def.id, def.file)) continue;
        optional_volume(reader, def.volume);
        if (reader.has("max_voices")) {
            if (const auto value = reader.integer("max_voices", 1, kMaxVoicesPerSound)) {
                def.max_voices = static_cast<int>(*value);
            }
        }
        if (reader.has("pitch_jitter")) {
            if (const auto value = reader.number("pitch_jitter", 0.0, kMaxPitchJitter)) {
                def.pitch_jitter = static_cast<float>(*value);
            }
        }
        check_unique(root, seen, def.id, path);
        catalog.sounds.push_back(std::move(def));
    }
}

void read_music(JsonReader& root, SoundCatalog& catalog) {
    if (!root.has("music")) return;
    const auto* list = root.array("music", kMaxMusicDefs);
    if (list == nullptr) return;
    std::set<std::string> seen;
    for (std::size_t i = 0; i < list->size(); ++i) {
        const std::string path = root.index_path("music", i);
        JsonReader reader((*list)[i], root.file(), path, root.errors());
        if (!reader.valid()) continue;
        MusicDef def;
        if (!read_id_and_file(reader, def.id, def.file)) continue;
        optional_volume(reader, def.volume);
        check_unique(root, seen, def.id, path);
        catalog.music.push_back(std::move(def));
    }
}

}  // namespace

content::LoadResult<SoundCatalog> parse_sound_catalog(const nlohmann::json& document, const std::string& file) {
    content::ErrorList errors;
    JsonReader reader(document, file, "", errors);
    if (!reader.valid()) return {std::nullopt, errors.take()};
    const auto version = reader.integer("schema_version", 1, std::numeric_limits<std::int32_t>::max());
    if (version && *version != kSoundCatalogSchemaVersion) {
        reader.error("schema_version", "unsupported schema version " + std::to_string(*version));
    }
    SoundCatalog catalog;
    read_sounds(reader, catalog);
    read_music(reader, catalog);
    if (!errors.empty()) return {std::nullopt, errors.take()};
    return {std::move(catalog), {}};
}

content::LoadResult<SoundCatalog> load_sound_catalog_file(const std::filesystem::path& content_root,
                                                          std::string_view path) {
    content::ErrorList errors;
    const std::string name(path);
    // 1) 파일 위치가 콘텐츠 폴더 안인지 확인
    const auto file = content::resolve_content_path(content_root, path);
    if (!file) {
        errors.add(name, "", "path must stay inside the content folder");
        return {std::nullopt, errors.take()};
    }
    // 2) 읽어서 JSON으로 바꾸고  3) 검사
    const auto document = content::read_json_file(*file, name, errors);
    if (!document) return {std::nullopt, errors.take()};
    return parse_sound_catalog(*document, name);
}

}  // namespace wind::engine
