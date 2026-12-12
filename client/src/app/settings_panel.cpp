// 이 파일은 무엇을 하나요?
// 설정 화면 열기·닫기, 키를 설정 화면 입력으로 바꾸기, 적용하기. (17b)

#include "app/settings_panel.hpp"

#include "app/app_context.hpp"
#include "app/settings_keeper.hpp"
#include "engine/input/input_state.hpp"
#include "engine/platform/sdl_platform.hpp"
#include "game/input/input_bindings.hpp"

#include "wind/log.hpp"

#include <array>
#include <vector>
#include <utility>

namespace wind::client {
namespace {

// 키 동작 → 설정 화면 입력. 확인은 Enter만 (공격·살펴보기 키를 바꾸는 중일 수 있어서)
constexpr std::array<std::pair<game::Action, game::SettingsInput>, 6> kKeys{{
    {game::Action::UiUp, game::SettingsInput::Up},
    {game::Action::UiDown, game::SettingsInput::Down},
    {game::Action::UiLeft, game::SettingsInput::Left},
    {game::Action::UiRight, game::SettingsInput::Right},
    {game::Action::Confirm, game::SettingsInput::Confirm},
    {game::Action::Back, game::SettingsInput::Back},
}};

}  // namespace

void SettingsPanel::open() {
    menu_.emplace(app_.settings.settings(), app_.platform.max_window_scale());
    view_.reset(*menu_);
    log::info("Settings opened");
}

bool SettingsPanel::handle_input(const engine::InputState& input) {
    if (!menu_) return false;
    // 키 설정 표가 기다리는 중: 이 장에 처음 누른 키를 그대로 (Esc·Backspace도 표가 알아서)
    if (menu_->waiting_for_key()) {
        menu_->capture(input.first_pressed());
        return false;
    }
    std::vector<game::SettingsInput> inputs;
    for (const auto& [action, settings_input] : kKeys) {
        if (app_.bindings.pressed(action, input)) inputs.push_back(settings_input);
    }
    if (input.pressed(engine::Key::Backspace)) inputs.push_back(game::SettingsInput::Clear);  // 키 칸 비우기

    bool applied = false;
    for (const auto settings_input : inputs) {
        if (!menu_ || menu_->waiting_for_key()) break;  // 닫혔거나 이번 입력으로 기다리기 시작했어요
        switch (menu_->handle(settings_input)) {
            case game::SettingsMenu::Result::None: break;
            case game::SettingsMenu::Result::Apply:
                // 적용: 화면·VSync·프레임 제한·키를 바꾸고 파일에 써요 (키 버튼표도 이때 바뀌어요)
                (void)app_.settings.apply(menu_->applied(), {app_.platform, app_.pacer, app_.bindings, app_.audio});
                applied = true;
                break;
            case game::SettingsMenu::Result::Close:
                menu_.reset();
                log::info("Settings closed");
                break;
        }
    }
    return applied;
}

void SettingsPanel::update(float dt_seconds) {
    if (menu_) view_.update(dt_seconds, *menu_);
}

void SettingsPanel::draw(engine::UiPainter& painter, engine::Vec2 screen) const {
    if (menu_) view_.draw(painter, screen, *menu_);
}

}  // namespace wind::client
