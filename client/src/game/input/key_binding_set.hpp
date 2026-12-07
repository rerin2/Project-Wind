#pragma once

// 이 파일은 무엇을 하나요?
// 플레이어가 바꿀 수 있는 키 연결표예요. (명세 5.8, 13.4, 17b)
// - 바꿀 수 있는 동작은 16개(이동 넷·달리기·구르기·공격·마술·마술 고르기·살펴보기·메뉴·가방·단축 칸 넷)이고,
//   동작마다 키 칸이 3개 있어요(예: 구르기 = Space · K · X). 빈 칸도 돼요.
// - 고정 키(Esc·Enter·Backspace·F키)는 어느 칸에도 넣을 수 없어요. 메뉴를 여닫고 고르는 키라서,
//   잘못 바꿔도 설정 화면으로 돌아올 수 있어요.
// - 이미 다른 칸에 있는 키를 넣으면 두 칸의 키를 맞바꿔요(한 키는 한 칸에만 있어요).
// - make_bindings가 이 표에 고정 키(확인·뒤로·디버그·메뉴 고르기 화살표)를 더해 게임이 쓰는 InputBindings를 만들어요.
// SDL도 파일도 몰라요. 파일 읽기·쓰기는 game/settings/settings_file이 해요.

#include "engine/input/input_state.hpp"
#include "game/input/action.hpp"
#include "game/input/input_bindings.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace wind::game {

// 바꿀 수 있는 동작 (화면에 보이는 순서)
inline constexpr std::array<Action, 16> kRebindableActions{
    Action::MoveUp,   Action::MoveDown,  Action::MoveLeft,  Action::MoveRight,  Action::Run,        Action::Dodge,
    Action::Attack,   Action::Cast,      Action::NextSpell, Action::Interact,   Action::Menu,       Action::ToggleBag,
    Action::QuickSlot1, Action::QuickSlot2, Action::QuickSlot3, Action::QuickSlot4};
inline constexpr std::size_t kRebindableCount = kRebindableActions.size();
// 동작마다 키 칸 수
inline constexpr std::size_t kKeysPerAction = 3;

class KeyBindingSet {
public:
    // 키 넣기 결과
    enum class Assign : std::uint8_t {
        Placed,    // 빈 칸이던 키를 넣었거나, 같은 키라 바뀐 것이 없어요
        Swapped,   // 다른 칸에 있던 키라서 두 칸을 맞바꿨어요
        Reserved,  // 고정 키(Esc·Enter·Backspace·F키)라 넣을 수 없어요 (아무것도 안 바뀜)
        Invalid,   // 범위 밖 칸이거나 모르는 키 (아무것도 안 바뀜)
    };

    // 처음 게임을 켰을 때의 키 (명세 13.4)
    [[nodiscard]] static KeyBindingSet defaults();
    // 고정 키인가요? (Unknown도 넣을 수 없어서 true)
    [[nodiscard]] static bool is_reserved(engine::Key key);
    // 동작 줄 이름 ("위로 가기", "공격" 등, 키 설정 화면용)
    [[nodiscard]] static std::string_view label(std::size_t row);
    // 동작 줄의 파일 이름 ("move_up", "attack" 등, settings.json용)
    [[nodiscard]] static std::string_view id(std::size_t row);

    // row번째 동작의 slot번째 칸 (범위 밖이나 빈 칸이면 Unknown)
    [[nodiscard]] engine::Key key(std::size_t row, std::size_t slot) const;
    // row·slot 칸에 키를 넣어요 (규칙은 맨 위 설명)
    Assign assign(std::size_t row, std::size_t slot, engine::Key key);
    // 칸을 비워요 (범위 밖이면 아무것도 안 해요)
    void clear(std::size_t row, std::size_t slot);
    // 이 동작에 키가 하나도 없나요? (화면이 경고 색으로 보여 줘요)
    [[nodiscard]] bool empty(std::size_t row) const;

    friend bool operator==(const KeyBindingSet&, const KeyBindingSet&) = default;

private:
    std::array<std::array<engine::Key, kKeysPerAction>, kRebindableCount> keys_{};
};

// 바꿀 수 있는 키 + 고정 키 → 게임이 쓰는 연결표
[[nodiscard]] InputBindings make_bindings(const KeyBindingSet& set);

}  // namespace wind::game
