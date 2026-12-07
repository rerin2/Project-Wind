// 이 파일은 무엇을 하나요?
// settings.json 읽기·쓰기: 칸마다 모양·범위를 확인하고, 틀린 칸은 기본값으로 되돌려요. (17b)

#include "game/settings/settings_file.hpp"

#include "engine/input/key_names.hpp"
#include "wind/content/error_list.hpp"
#include "wind/content/json_file.hpp"
#include "wind/save/atomic_file.hpp"

#include <string_view>
#include <system_error>

namespace wind::game {
namespace {

using nlohmann::json;

constexpr std::string_view kWindowed = "windowed";
constexpr std::string_view kFullscreen = "fullscreen";

// obj 안의 name 칸 (없거나 obj가 객체가 아니면 nullptr)
const json* field(const json& obj, std::string_view name) {
    if (!obj.is_object()) return nullptr;
    const auto it = obj.find(name);
    return it == obj.end() ? nullptr : &*it;
}

// 정수 칸 읽기: 없으면 그대로, 정수가 아니거나 범위 밖이면 이유를 적고 그대로
void read_int(const json& obj, std::string_view section, std::string_view name, int min, int max, int& out,
              std::vector<std::string>& problems) {
    const json* value = field(obj, name);
    if (value == nullptr) return;  // 없는 칸은 기본값 (옛 파일에 새 칸이 없을 수 있어요)
    if (!value->is_number_integer() || value->get<std::int64_t>() < min || value->get<std::int64_t>() > max) {
        problems.push_back(std::string(section) + "." + std::string(name) + ": expected a whole number " +
                           std::to_string(min) + "-" + std::to_string(max));
        return;
    }
    out = static_cast<int>(value->get<std::int64_t>());
}

// 참/거짓 칸 읽기
void read_bool(const json& obj, std::string_view section, std::string_view name, bool& out,
               std::vector<std::string>& problems) {
    const json* value = field(obj, name);
    if (value == nullptr) return;
    if (!value->is_boolean()) {
        problems.push_back(std::string(section) + "." + std::string(name) + ": expected true or false");
        return;
    }
    out = value->get<bool>();
}

// 묶음 칸(display 등): 없으면 빈 객체처럼, 객체가 아니면 이유를 적어요
const json& section(const json& root, std::string_view name, std::vector<std::string>& problems) {
    static const json kEmpty = json::object();
    const json* value = field(root, name);
    if (value == nullptr) return kEmpty;
    if (!value->is_object()) {
        problems.push_back(std::string(name) + ": expected an object");
        return kEmpty;
    }
    return *value;
}

void read_display(const json& root, GameSettings& s, std::vector<std::string>& problems) {
    const json& d = section(root, "display", problems);
    if (const json* mode = field(d, "window_mode")) {
        if (mode->is_string() && mode->get<std::string>() == kWindowed) {
            s.window_mode = WindowMode::Windowed;
        } else if (mode->is_string() && mode->get<std::string>() == kFullscreen) {
            s.window_mode = WindowMode::Fullscreen;
        } else {
            problems.push_back("display.window_mode: expected \"windowed\" or \"fullscreen\"");
        }
    }
    read_int(d, "display", "window_scale", GameSettings::kMinScale, GameSettings::kMaxScale, s.window_scale,
             problems);
    read_bool(d, "display", "vsync", s.vsync, problems);
    int limit = s.frame_limit;
    read_int(d, "display", "frame_limit", 0, 1000, limit, problems);
    if (is_frame_limit(limit)) {
        s.frame_limit = limit;
    } else {
        problems.push_back("display.frame_limit: expected 30, 60, 120, 144 or 0");
    }
}

void read_percents(const json& root, GameSettings& s, std::vector<std::string>& problems) {
    const json& a = section(root, "accessibility", problems);
    read_int(a, "accessibility", "shake", 0, 100, s.shake_percent, problems);
    read_int(a, "accessibility", "flash", 0, 100, s.flash_percent, problems);
    const json& v = section(root, "audio", problems);
    read_int(v, "audio", "master", 0, 100, s.master_volume, problems);
    read_int(v, "audio", "music", 0, 100, s.music_volume, problems);
    read_int(v, "audio", "effects", 0, 100, s.effects_volume, problems);
}

// 한 동작의 키 목록(최대 3칸, 키 이름 또는 null)을 표에 넣어요. 틀리면 이유를 돌려줘요
std::string read_action_keys(const json& list, std::size_t row, KeyBindingSet& keys) {
    const std::string name = "keys." + std::string(KeyBindingSet::id(row));
    if (!list.is_array() || list.size() > kKeysPerAction) {
        return name + ": expected a list of up to 3 key names";
    }
    for (std::size_t slot = 0; slot < kKeysPerAction; ++slot) {
        keys.clear(row, slot);
        if (slot >= list.size() || list[slot].is_null()) continue;  // 빈 칸
        const auto key = list[slot].is_string() ? engine::key_from_id(list[slot].get<std::string>()) : std::nullopt;
        if (!key || KeyBindingSet::is_reserved(*key)) return name + ": unknown or fixed key";
        // 이미 다른 칸에 있는 키면 맞바꾸기가 일어나요 = 파일에 같은 키가 두 번 있어요
        if (keys.assign(row, slot, *key) != KeyBindingSet::Assign::Placed) return name + ": key used twice";
    }
    return {};
}

void read_keys(const json& root, GameSettings& s, std::vector<std::string>& problems) {
    const json* keys_json = field(root, "keys");
    if (keys_json == nullptr) return;
    if (!keys_json->is_object()) {
        problems.push_back("keys: expected an object (key settings reset to defaults)");
        return;
    }
    // 빈 표에서 시작해 파일에 있는 동작만 채우고, 없는 동작은 기본 키를 채워요
    KeyBindingSet keys = KeyBindingSet::defaults();
    KeyBindingSet parsed;
    std::vector<std::size_t> missing;
    for (std::size_t row = 0; row < kRebindableCount; ++row) {
        const json* list = field(*keys_json, KeyBindingSet::id(row));
        if (list == nullptr) {
            missing.push_back(row);
            continue;
        }
        if (auto problem = read_action_keys(*list, row, parsed); !problem.empty()) {
            problems.push_back(problem + " (key settings reset to defaults)");
            return;
        }
    }
    for (const std::size_t row : missing) {  // 없는 동작 = 기본 키 (겹치면 전체를 기본으로)
        for (std::size_t slot = 0; slot < kKeysPerAction; ++slot) {
            const engine::Key key = keys.key(row, slot);
            if (key == engine::Key::Unknown) continue;
            if (parsed.assign(row, slot, key) != KeyBindingSet::Assign::Placed) {
                problems.push_back("keys." + std::string(KeyBindingSet::id(row)) +
                                   ": default key already used (key settings reset to defaults)");
                return;
            }
        }
    }
    s.keys = parsed;
}

}  // namespace

json settings_to_json(const GameSettings& s) {
    json keys = json::object();
    for (std::size_t row = 0; row < kRebindableCount; ++row) {
        json list = json::array();
        for (std::size_t slot = 0; slot < kKeysPerAction; ++slot) {
            const engine::Key key = s.keys.key(row, slot);
            if (key == engine::Key::Unknown) {
                list.push_back(nullptr);
            } else {
                list.push_back(std::string(engine::key_id(key)));
            }
        }
        keys[std::string(KeyBindingSet::id(row))] = std::move(list);
    }
    return {
        {"settings_version", kSettingsVersion},
        {"display",
         {{"window_mode", std::string(s.window_mode == WindowMode::Fullscreen ? kFullscreen : kWindowed)},
          {"window_scale", s.window_scale},
          {"vsync", s.vsync},
          {"frame_limit", s.frame_limit}}},
        {"accessibility", {{"shake", s.shake_percent}, {"flash", s.flash_percent}}},
        {"audio", {{"master", s.master_volume}, {"music", s.music_volume}, {"effects", s.effects_volume}}},
        {"keys", std::move(keys)},
    };
}

GameSettings settings_from_json(const json& root, std::vector<std::string>& problems) {
    GameSettings s;  // 기본값에서 시작
    if (!root.is_object()) {
        problems.push_back("settings: expected an object");
        return s;
    }
    read_display(root, s, problems);
    read_percents(root, s, problems);
    read_keys(root, s, problems);
    return s;
}

SettingsLoad load_settings(const std::filesystem::path& file) {
    SettingsLoad result;
    std::error_code ec;
    if (!std::filesystem::exists(file, ec)) {
        if (ec) {  // 있는지조차 모르면 읽을 수 없는 것으로
            result.status = SettingsLoad::Status::Unreadable;
            result.problems.push_back("cannot check the settings file: " + ec.message());
        }
        return result;  // 없으면 Missing + 기본값
    }
    content::ErrorList errors;
    const auto root = content::read_json_file(file, "settings.json", errors, kMaxSettingsBytes);
    if (!root) {  // 너무 크거나, 읽을 수 없거나, JSON이 아니에요
        result.status = SettingsLoad::Status::Unreadable;
        for (const auto& e : errors.items()) result.problems.push_back(e.message);
        return result;
    }
    // 형식 번호가 다르면 칸 뜻이 다를 수 있어서 통째로 기본값 (다음 "적용" 때 지금 형식으로 다시 써요)
    const json* version = field(*root, "settings_version");
    if (version == nullptr || !version->is_number_integer() || version->get<std::int64_t>() != kSettingsVersion) {
        result.status = SettingsLoad::Status::Unreadable;
        result.problems.push_back("settings_version: expected " + std::to_string(kSettingsVersion));
        return result;
    }
    result.settings = settings_from_json(*root, result.problems);
    result.status = result.problems.empty() ? SettingsLoad::Status::Ok : SettingsLoad::Status::Repaired;
    return result;
}

bool save_settings(const std::filesystem::path& file, const GameSettings& settings, std::string& error) {
    std::error_code ec;
    if (file.has_parent_path()) {
        std::filesystem::create_directories(file.parent_path(), ec);  // 이미 있으면 그대로
        if (ec) {
            error = "cannot create the settings folder: " + ec.message();
            return false;
        }
    }
    return save::write_file_atomically(file, settings_to_json(settings).dump(2) + "\n", error);
}

}  // namespace wind::game
