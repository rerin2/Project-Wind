#pragma once

// 이 파일은 무엇을 하나요?
// 타이틀 화면 첫 메뉴의 "생각하는 부분"이에요. (명세 13.1, 17a) 그리기는 app 층이 해요.
// 항목: 새 게임 · 이어하기 · 설정 · 게임 끄기
// - 이어하기는 불러올 저장(또는 손상 확인이 필요한 저장)이 있는 슬롯이 있을 때만 켜져요.
// - 설정은 17b부터 켜져요: 고르면 타이틀 위에 설정 화면이 열려요.
// - 위·아래는 켜진 항목만 지나가고, 끝에서 반대쪽 끝으로 돌아가요 (FocusList).
// - 처음 고른 항목: 이어할 저장이 있으면 "이어하기", 없으면 "새 게임".

#include "engine/ui/focus_list.hpp"
#include "game/ui/menu_input.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace wind::game {

class TitleMenu {
public:
    enum class Item : std::uint8_t { NewGame, Continue, Settings, Quit };
    static constexpr std::size_t kItemCount = 4;

    // can_continue: 이어할 저장이 있나요
    explicit TitleMenu(bool can_continue);

    // 입력 하나를 처리해요. Enter로 켜진 항목을 고르면 그 항목, 아니면 nullopt
    // (Esc는 아무것도 안 해요: 첫 화면이라 돌아갈 곳이 없어요)
    [[nodiscard]] std::optional<Item> handle(MenuInput input);

    [[nodiscard]] Item current() const { return static_cast<Item>(focus_.current()); }
    [[nodiscard]] bool enabled(Item item) const { return focus_.enabled(static_cast<std::size_t>(item)); }
    // 화면에 보일 이름
    [[nodiscard]] static std::string_view label(Item item);

private:
    engine::FocusList focus_{kItemCount};
};

}  // namespace wind::game
