// 이 파일은 무엇을 하나요?
// 타이틀 첫 메뉴의 실제 동작이에요 (title_menu.hpp 설명 참고).

#include "game/ui/title_menu.hpp"

namespace wind::game {

TitleMenu::TitleMenu(bool can_continue) {
    focus_.set_enabled(static_cast<std::size_t>(Item::Continue), can_continue);
    focus_.set_enabled(static_cast<std::size_t>(Item::Settings), false);  // 설정 화면은 17b
    // 이어할 저장이 있으면 이어하기부터 (대부분 이어서 하니까요)
    if (can_continue) focus_.move(1);
}

std::optional<TitleMenu::Item> TitleMenu::handle(MenuInput input) {
    switch (input) {
        case MenuInput::Up: focus_.move(-1); break;
        case MenuInput::Down: focus_.move(1); break;
        case MenuInput::Confirm:
            if (focus_.enabled(focus_.current())) return current();
            break;
        case MenuInput::Left:
        case MenuInput::Right:
        case MenuInput::Back: break;
    }
    return std::nullopt;
}

std::string_view TitleMenu::label(Item item) {
    switch (item) {
        case Item::NewGame: return "새 게임";
        case Item::Continue: return "이어하기";
        case Item::Settings: return "설정";
        case Item::Quit: return "게임 끄기";
    }
    return "";
}

}  // namespace wind::game
