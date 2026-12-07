#pragma once

// 이 파일은 무엇을 하나요?
// 타이틀 화면 전체의 흐름이에요. (명세 13.1, 17a) 그리기는 app 층(TitleView)이 해요.
//
//   로고 등장 ──(다 나타나거나 아무 키)──▶ 메뉴 ──새 게임──▶ 슬롯(새 게임) ──▶ 이름 입력 ──▶ 끝: 새 게임
//                                          │                 ▲ Esc            ▲ Esc
//                                          ├──이어하기──▶ 슬롯(이어하기) ──▶ 끝: 이어하기
//                                          ├──설정──▶ (앱이 설정 화면을 열어요, 17b)
//                                          └──게임 끄기──▶ 끝: 끄기
//
// 입력은 TitleInput 한 묶음으로 받아서 창 없이 테스트할 수 있어요.
// 시간(로고 트윈·메뉴 나타나기)도 여기서 세요. 그리는 쪽은 진행 정도(0~1)만 읽어요.

#include "game/save/slot_summary.hpp"
#include "game/ui/name_entry.hpp"
#include "game/ui/slot_picker.hpp"
#include "game/ui/title_menu.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace wind::game {

// 한 장에 들어온 입력
struct TitleInput {
    bool up = false;
    bool down = false;
    bool confirm = false;
    bool back = false;
    std::string_view typed;    // 확정된 글자 (이름 입력)
    bool composing = false;    // 조합 중인 글자가 있나 (이름 입력)
    int backspaces = 0;        // Backspace 횟수 (이름 입력)
};

// 타이틀이 끝난 뒤 할 일
struct TitleChoice {
    enum class Kind : std::uint8_t { NewGame, Continue, Quit };
    Kind kind = Kind::Quit;
    int slot = 1;
    std::string hero_name;  // 새 게임일 때 지은 이름
};

class TitleScreen {
public:
    enum class Page : std::uint8_t { Logo, Menu, Slots, Name };

    // 로고가 나타나는 시간, 메뉴가 나타나는 시간 (초)
    static constexpr float kLogoSeconds = 1.6f;
    static constexpr float kMenuFadeSeconds = 0.45f;

    explicit TitleScreen(const std::array<SlotSummary, 3>& slots);

    // 화면 한 장: 시계를 돌리고 입력을 처리해요. 끝났으면 할 일을 돌려줘요 (한 번만)
    [[nodiscard]] std::optional<TitleChoice> update(float dt_seconds, const TitleInput& input);

    [[nodiscard]] Page page() const { return page_; }
    // 이름 입력 중인가요? (앱이 글자 입력을 켜요)
    [[nodiscard]] bool wants_text() const { return page_ == Page::Name; }
    // 로고 등장 진행 0~1, 메뉴 나타나기 0~1
    [[nodiscard]] float logo_progress() const;
    [[nodiscard]] float menu_progress() const;
    // 지금 화면에 오른 지 몇 초 (창이 "톡" 나타나는 트윈용)
    [[nodiscard]] float page_seconds() const { return page_seconds_; }
    // 전체 시간 (로고 반짝임 같은 반복 연출용)
    [[nodiscard]] float seconds() const { return seconds_; }

    [[nodiscard]] const TitleMenu& menu() const { return menu_; }
    // 슬롯 화면 (Slots·Name 페이지에서만 있어요)
    [[nodiscard]] const std::optional<SlotPicker>& picker() const { return picker_; }
    [[nodiscard]] const NameEntry& name_entry() const { return name_; }
    // 메뉴에서 "설정"을 골랐나요? 한 번 읽으면 지워져요 (앱이 설정 화면을 열어요, 17b)
    [[nodiscard]] bool take_settings_request() { return std::exchange(settings_requested_, false); }

private:
    std::optional<TitleChoice> update_menu(const TitleInput& input);
    std::optional<TitleChoice> update_slots(const TitleInput& input);
    std::optional<TitleChoice> update_name(const TitleInput& input);
    void go(Page page);

    std::array<SlotSummary, 3> slots_;
    TitleMenu menu_;
    std::optional<SlotPicker> picker_;
    NameEntry name_;
    int chosen_slot_ = 1;      // 새 게임으로 고른 슬롯 (이름을 짓는 동안 기억)
    Page page_ = Page::Logo;
    float seconds_ = 0.0f;       // 타이틀에 온 뒤 흐른 시간
    float page_seconds_ = 0.0f;  // 지금 페이지에 온 뒤 흐른 시간
    float menu_seconds_ = 0.0f;  // 메뉴가 나타나기 시작한 뒤 (로고를 건너뛰면 바로)
    bool done_ = false;
    bool settings_requested_ = false;  // 메뉴에서 설정을 골랐어요 (17b)
};

}  // namespace wind::game
