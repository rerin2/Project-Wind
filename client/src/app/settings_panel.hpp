#pragma once

// 이 파일은 무엇을 하나요?
// 설정 화면을 게임 루프에 잇는 곳이에요. (17b) 타이틀과 일시정지 메뉴가 같이 써요.
// - open: 지금 설정으로 설정 화면(game::SettingsMenu)을 새로 만들어요.
// - 열려 있으면 키를 설정 화면 입력으로 바꿔 넘겨요(메뉴 고르기는 화살표가 늘 돼요).
//   키 설정 표가 키를 기다리면 그 장에 처음 누른 키를 그대로 넘겨요.
// - "적용"이면 SettingsKeeper로 화면·키에 반영하고 파일에 써요. "닫기"면 화면을 치워요.
// - 그리기는 SettingsView가 해요.

#include "app/settings_view.hpp"
#include "engine/core/math.hpp"
#include "game/ui/settings_menu.hpp"

#include <optional>

namespace wind::engine {
class InputState;
class UiPainter;
}  // namespace wind::engine

namespace wind::client {

struct AppContext;

class SettingsPanel {
public:
    explicit SettingsPanel(AppContext& app) : app_(app) {}

    void open();
    // 적용하지 않은 변경은 버리고 닫아요 (일시정지 메뉴가 저절로 닫힐 때: 쓰러짐 등)
    void close() { menu_.reset(); }
    [[nodiscard]] bool is_open() const { return menu_.has_value(); }
    // 키 처리 (열려 있을 때만). 이번 장에 설정을 적용했으면 true (필드가 흔들림·번쩍임을 다시 받아요)
    bool handle_input(const engine::InputState& input);
    void update(float dt_seconds);
    void draw(engine::UiPainter& painter, engine::Vec2 screen) const;

private:
    AppContext& app_;
    std::optional<game::SettingsMenu> menu_;
    SettingsView view_;
};

}  // namespace wind::client
