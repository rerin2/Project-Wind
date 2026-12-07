// 이 파일은 무엇을 하나요?
// 키 이름표: 키 → 파일 이름(id)·화면 이름(label), 파일 이름 → 키. (17b)

#include "engine/input/key_names.hpp"

#include <array>
#include <cstddef>

namespace wind::engine {
namespace {

// 키 하나의 두 이름
struct KeyName {
    std::string_view id;     // 파일·실행 옵션용 (소문자)
    std::string_view label;  // 화면용
};

constexpr std::size_t kKeyCount = static_cast<std::size_t>(Key::Count);

// 표를 Key 순서대로 채워요. 키를 더했는데 이름을 안 적으면 아래 static_assert가 알려 줘요.
constexpr std::array<KeyName, kKeyCount> kNames{{
    {"", "?"},  // Unknown
    {"up", "↑"},
    {"down", "↓"},
    {"left", "←"},
    {"right", "→"},
    {"a", "A"}, {"b", "B"}, {"c", "C"}, {"d", "D"}, {"e", "E"}, {"f", "F"}, {"g", "G"},
    {"h", "H"}, {"i", "I"}, {"j", "J"}, {"k", "K"}, {"l", "L"}, {"m", "M"}, {"n", "N"},
    {"o", "O"}, {"p", "P"}, {"q", "Q"}, {"r", "R"}, {"s", "S"}, {"t", "T"}, {"u", "U"},
    {"v", "V"}, {"w", "W"}, {"x", "X"}, {"y", "Y"}, {"z", "Z"},
    {"0", "0"}, {"1", "1"}, {"2", "2"}, {"3", "3"}, {"4", "4"},
    {"5", "5"}, {"6", "6"}, {"7", "7"}, {"8", "8"}, {"9", "9"},
    {"esc", "Esc"},
    {"enter", "Enter"},
    {"space", "Space"},
    {"tab", "Tab"},
    {"shift", "Shift"},
    {"ctrl", "Ctrl"},
    {"alt", "Alt"},
    {"backspace", "Backspace"},
    {"f3", "F3"},
    {"f4", "F4"},
    {"f5", "F5"},
    {"f6", "F6"},
    {"f7", "F7"},
    {"f12", "F12"},
}};

// 표의 몇몇 자리가 Key 순서와 맞는지 컴파일할 때 확인해요 (끼워 넣다 밀리는 실수를 잡아요)
static_assert(kNames[static_cast<std::size_t>(Key::A)].id == "a");
static_assert(kNames[static_cast<std::size_t>(Key::Z)].id == "z");
static_assert(kNames[static_cast<std::size_t>(Key::Num0)].id == "0");
static_assert(kNames[static_cast<std::size_t>(Key::Num9)].id == "9");
static_assert(kNames[static_cast<std::size_t>(Key::Escape)].id == "esc");
static_assert(kNames[static_cast<std::size_t>(Key::F12)].id == "f12");

// 키 → 표 자리 (범위 밖이면 Unknown 자리)
constexpr std::size_t slot(Key key) {
    const auto i = static_cast<std::size_t>(key);
    return i < kKeyCount ? i : 0;
}

}  // namespace

std::string_view key_id(Key key) {
    return kNames[slot(key)].id;
}

std::string_view key_label(Key key) {
    return kNames[slot(key)].label;
}

// 표를 처음부터 훑어요 (키가 60개쯤이라 충분히 빨라요)
std::optional<Key> key_from_id(std::string_view id) {
    if (id.empty()) return std::nullopt;  // Unknown의 빈 이름과 헷갈리지 않게
    for (std::size_t i = 1; i < kKeyCount; ++i) {
        if (kNames[i].id == id) return static_cast<Key>(i);
    }
    return std::nullopt;
}

}  // namespace wind::engine
