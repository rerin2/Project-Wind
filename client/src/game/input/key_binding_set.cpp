// 이 파일은 무엇을 하나요?
// 바꿀 수 있는 키 연결표: 기본값, 넣기(맞바꾸기)·비우기, 게임용 연결표 만들기. (17b)

#include "game/input/key_binding_set.hpp"

#include <initializer_list>

namespace wind::game {
namespace {

using engine::Key;

// 동작 줄 이름 (kRebindableActions와 같은 순서)
constexpr std::array<std::string_view, kRebindableCount> kLabels{
    "위로 가기", "아래로 가기", "왼쪽으로 가기", "오른쪽으로 가기", "달리기",    "구르기",
    "공격",      "마술 쓰기",   "마술 고르기",   "살펴보기·쉬기",   "메뉴 열기", "가방 열기",
    "단축 칸 1", "단축 칸 2",   "단축 칸 3",     "단축 칸 4"};
// 동작 줄의 파일 이름 (같은 순서, settings.json의 "keys" 칸 이름)
constexpr std::array<std::string_view, kRebindableCount> kIds{
    "move_up", "move_down",  "move_left", "move_right", "run",  "dodge",   "attack",  "cast",
    "next_spell", "interact", "menu",     "bag",        "quick_1", "quick_2", "quick_3", "quick_4"};

// 메뉴 고르기 동작과 그 동작을 따라가는 이동 동작, 언제나 되는 화살표 키
struct UiMove {
    Action ui;
    Action move;
    Key arrow;
};
constexpr std::array<UiMove, 4> kUiMoves{{
    {Action::UiUp, Action::MoveUp, Key::Up},
    {Action::UiDown, Action::MoveDown, Key::Down},
    {Action::UiLeft, Action::MoveLeft, Key::Left},
    {Action::UiRight, Action::MoveRight, Key::Right},
}};

// 동작이 표의 몇 번째 줄인지 (없으면 kRebindableCount)
constexpr std::size_t row_of(Action action) {
    for (std::size_t i = 0; i < kRebindableCount; ++i) {
        if (kRebindableActions[i] == action) return i;
    }
    return kRebindableCount;
}

}  // namespace

KeyBindingSet KeyBindingSet::defaults() {
    KeyBindingSet set;
    // 줄 번호 대신 동작으로 적어서 순서를 바꿔도 안전해요
    const auto put = [&set](Action action, std::initializer_list<Key> keys) {
        std::size_t slot = 0;
        for (const Key key : keys) set.keys_[row_of(action)][slot++] = key;
    };
    put(Action::MoveUp, {Key::Up, Key::W});
    put(Action::MoveDown, {Key::Down, Key::S});
    put(Action::MoveLeft, {Key::Left, Key::A});
    put(Action::MoveRight, {Key::Right, Key::D});
    put(Action::Run, {Key::Shift});
    put(Action::Dodge, {Key::Space, Key::K, Key::X});
    put(Action::Attack, {Key::J, Key::Z});
    put(Action::Cast, {Key::L, Key::C});
    put(Action::NextSpell, {Key::Q});
    put(Action::Interact, {Key::E});   // 캣닢 쿠션에서 쉬기 (13b)
    put(Action::Menu, {Key::Tab});     // Esc는 고정으로 늘 메뉴를 열어요
    put(Action::ToggleBag, {Key::I});  // 14c
    put(Action::QuickSlot1, {Key::Num1});
    put(Action::QuickSlot2, {Key::Num2});
    put(Action::QuickSlot3, {Key::Num3});
    put(Action::QuickSlot4, {Key::Num4});
    return set;
}

// 메뉴를 다루는 키와 개발자 키는 고정이에요
bool KeyBindingSet::is_reserved(Key key) {
    switch (key) {
        case Key::Unknown:
        case Key::Count:
        case Key::Escape:
        case Key::Enter:
        case Key::Backspace:
        case Key::F3:
        case Key::F4:
        case Key::F5:
        case Key::F6:
        case Key::F7:
        case Key::F12: return true;
        default: return false;
    }
}

std::string_view KeyBindingSet::label(std::size_t row) {
    return row < kRebindableCount ? kLabels[row] : std::string_view("?");
}

std::string_view KeyBindingSet::id(std::size_t row) {
    return row < kRebindableCount ? kIds[row] : std::string_view();
}

Key KeyBindingSet::key(std::size_t row, std::size_t slot) const {
    if (row >= kRebindableCount || slot >= kKeysPerAction) return Key::Unknown;
    return keys_[row][slot];
}

KeyBindingSet::Assign KeyBindingSet::assign(std::size_t row, std::size_t slot, Key key) {
    if (row >= kRebindableCount || slot >= kKeysPerAction || key >= Key::Count) return Assign::Invalid;
    if (is_reserved(key)) return Assign::Reserved;
    Key& target = keys_[row][slot];
    if (target == key) return Assign::Placed;  // 이미 그 키예요
    // 같은 키가 다른 칸에 있으면 그 칸에 이 칸의 옛 키를 줘요 (맞바꾸기, 옛 키가 없으면 그 칸은 비어요)
    for (auto& keys : keys_) {
        for (Key& other : keys) {
            if (other != key) continue;
            other = target;
            target = key;
            return Assign::Swapped;
        }
    }
    target = key;
    return Assign::Placed;
}

void KeyBindingSet::clear(std::size_t row, std::size_t slot) {
    if (row >= kRebindableCount || slot >= kKeysPerAction) return;
    keys_[row][slot] = Key::Unknown;
}

bool KeyBindingSet::empty(std::size_t row) const {
    if (row >= kRebindableCount) return true;
    for (const Key key : keys_[row]) {
        if (key != Key::Unknown) return false;
    }
    return true;
}

InputBindings make_bindings(const KeyBindingSet& set) {
    InputBindings b;
    // 1) 플레이어가 정한 키
    for (std::size_t row = 0; row < kRebindableCount; ++row) {
        for (std::size_t slot = 0; slot < kKeysPerAction; ++slot) {
            const Key key = set.key(row, slot);
            if (key != Key::Unknown) b.bind(kRebindableActions[row], key);
        }
    }
    // 2) 고정 키: 메뉴를 다루는 키 (설정을 망쳐도 메뉴로 돌아올 수 있게)
    b.bind(Action::Confirm, Key::Enter);
    b.bind(Action::Back, Key::Escape);
    b.bind(Action::Menu, Key::Escape);  // Esc는 언제나 일시정지 메뉴를 열어요 (명세 13.4)
    b.bind(Action::NextTab, Key::Tab);  // 메뉴 안에서 다음 탭 (15e)
    b.bind(Action::SortBag, Key::R);    // 가방 정렬 (14c, 가방 화면 안에서만)
    // 메뉴 고르기: 화살표 + 지금 이동 키
    for (const auto& m : kUiMoves) {
        b.bind(m.ui, m.arrow);
        const std::size_t row = row_of(m.move);
        for (std::size_t slot = 0; slot < kKeysPerAction; ++slot) {
            const Key key = set.key(row, slot);
            if (key != Key::Unknown) b.bind(m.ui, key);
        }
    }
    // 3) 개발자 키 (고정)
    b.bind(Action::ToggleDebug, Key::F3);
    b.bind(Action::ToggleCollision, Key::F4);
    b.bind(Action::SkipTime, Key::F5);
    b.bind(Action::NextWeather, Key::F6);
    b.bind(Action::ToggleUiTest, Key::F7);
    b.bind(Action::Screenshot, Key::F12);
    return b;
}

}  // namespace wind::game
