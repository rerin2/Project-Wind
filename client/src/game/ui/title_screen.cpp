// 이 파일은 무엇을 하나요?
// 타이틀 화면 흐름의 실제 동작이에요 (title_screen.hpp 그림 참고).

#include "game/ui/title_screen.hpp"

#include <algorithm>

namespace wind::game {
namespace {

// 이어할 수 있는 슬롯(저장 있음·손상)이 하나라도 있나요
bool any_continuable(const std::array<SlotSummary, 3>& slots) {
    return std::ranges::any_of(slots, [](const SlotSummary& s) {
        return s.state == SlotSummary::State::Ready || s.state == SlotSummary::State::Damaged;
    });
}

// 위·아래·확인·뒤로 중 이번 장에 누른 것 하나 (메뉴·슬롯 화면은 한 장에 하나만 처리해요)
std::optional<MenuInput> menu_key(const TitleInput& input) {
    if (input.confirm) return MenuInput::Confirm;
    if (input.back) return MenuInput::Back;
    if (input.up) return MenuInput::Up;
    if (input.down) return MenuInput::Down;
    return std::nullopt;
}

}  // namespace

TitleScreen::TitleScreen(const std::array<SlotSummary, 3>& slots) : slots_(slots), menu_(any_continuable(slots)) {}

std::optional<TitleChoice> TitleScreen::update(float dt_seconds, const TitleInput& input) {
    if (done_) return std::nullopt;  // 끝난 뒤에는 아무것도 안 해요 (앱이 페이드하는 동안)
    const float dt = std::max(dt_seconds, 0.0f);
    seconds_ += dt;
    page_seconds_ += dt;
    std::optional<TitleChoice> choice;
    switch (page_) {
        case Page::Logo:
            // 로고가 다 나타났거나, 기다리기 싫어서 키를 누르면 메뉴로 (그 키는 메뉴에 넘기지 않아요)
            if (seconds_ >= kLogoSeconds || menu_key(input)) go(Page::Menu);
            break;
        case Page::Menu: menu_seconds_ += dt; choice = update_menu(input); break;
        case Page::Slots: menu_seconds_ += dt; choice = update_slots(input); break;
        case Page::Name: menu_seconds_ += dt; choice = update_name(input); break;
    }
    done_ = choice.has_value();
    return choice;
}

std::optional<TitleChoice> TitleScreen::update_menu(const TitleInput& input) {
    const auto key = menu_key(input);
    if (!key) return std::nullopt;
    const auto item = menu_.handle(*key);
    if (!item) return std::nullopt;
    switch (*item) {
        case TitleMenu::Item::NewGame:
            picker_.emplace(SlotPicker::Purpose::NewGame, slots_);
            go(Page::Slots);
            break;
        case TitleMenu::Item::Continue:
            picker_.emplace(SlotPicker::Purpose::Continue, slots_);
            go(Page::Slots);
            break;
        case TitleMenu::Item::Quit: return TitleChoice{TitleChoice::Kind::Quit, 0, {}};
        case TitleMenu::Item::Settings: settings_requested_ = true; break;  // 앱이 설정 화면을 열어요 (17b)
    }
    return std::nullopt;
}

std::optional<TitleChoice> TitleScreen::update_slots(const TitleInput& input) {
    const auto key = menu_key(input);
    if (!key || !picker_) return std::nullopt;
    const auto result = picker_->handle(*key);
    switch (result.kind) {
        case SlotPicker::Result::Kind::Cancel:
            picker_.reset();
            go(Page::Menu);
            break;
        case SlotPicker::Result::Kind::Chosen:
            if (picker_->purpose() == SlotPicker::Purpose::Continue) {
                return TitleChoice{TitleChoice::Kind::Continue, result.slot, {}};
            }
            chosen_slot_ = result.slot;  // 새 게임: 이름을 지으러 가요
            name_ = NameEntry{};
            go(Page::Name);
            break;
        case SlotPicker::Result::Kind::None:
        case SlotPicker::Result::Kind::Denied: break;
    }
    return std::nullopt;
}

std::optional<TitleChoice> TitleScreen::update_name(const TitleInput& input) {
    const auto result = name_.handle(input.typed, input.composing, input.backspaces, input.confirm, input.back);
    switch (result.kind) {
        case NameEntry::Result::Kind::Done:
            return TitleChoice{TitleChoice::Kind::NewGame, chosen_slot_, result.name};
        case NameEntry::Result::Kind::Cancel: go(Page::Slots); break;  // 슬롯 화면은 그대로 남아 있어요
        case NameEntry::Result::Kind::None: break;
    }
    return std::nullopt;
}

void TitleScreen::go(Page page) {
    page_ = page;
    page_seconds_ = 0.0f;
}

float TitleScreen::logo_progress() const {
    if (page_ != Page::Logo) return 1.0f;  // 건너뛰었으면 바로 다 나타난 모습
    return std::clamp(seconds_ / kLogoSeconds, 0.0f, 1.0f);
}

float TitleScreen::menu_progress() const {
    if (page_ == Page::Logo) return 0.0f;
    return std::clamp(menu_seconds_ / kMenuFadeSeconds, 0.0f, 1.0f);
}

}  // namespace wind::game
