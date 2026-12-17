#pragma once

// 이 파일은 무엇을 하나요?
// 상점 창을 게임 루프에 잇는 곳이에요. (18b)
// - 키(방향키·Enter·E·공격·Tab·Esc)를 상점 입력으로 바꾸고, 거래를 계산대(ShopCounter)에 맡겨요.
// - 결과를 소리와 한 줄 글로 알려 줘요 ("회복 물약 3개를 샀어요", "룬이 모자라요").
// 열려 있는 동안 게임 루프는 박자를 돌리지 않아요 (시간 정지, 대화창과 같아요).

#include "app/shop_view.hpp"
#include "game/shop/shop_counter.hpp"
#include "game/ui/shop_screen.hpp"

#include <filesystem>
#include <optional>
#include <vector>

namespace wind::engine {
class InputState;
class ResourceManager;
class SdlAudio;
class UiPainter;
}  // namespace wind::engine
namespace wind::game {
class FieldState;
class HeroProgress;
class InputBindings;
}  // namespace wind::game

namespace wind::client {

struct ItemSetup;

class ShopPanel {
public:
    // 모두 이 패널보다 오래 살아 있어야 해요
    ShopPanel(engine::ResourceManager& resources, engine::SdlAudio& audio, ItemSetup& items, game::HeroProgress& progress);

    void open(shop::ShopData data);
    [[nodiscard]] bool is_open() const { return screen_.is_open(); }
    [[nodiscard]] bool visible() const { return view_.visible(); }

    // 열려 있으면 키를 처리해요. Esc를 상점이 썼으면 true
    bool handle_input(const engine::InputState& input, const game::InputBindings& bindings, game::FieldState& field);
    void update(float dt_seconds) { view_.update(dt_seconds, screen_); }
    void draw(engine::UiPainter& painter, engine::Vec2 size) const { view_.draw(painter, size, screen_, rows_); }

private:
    // count개를 거래하고 결과를 알려요
    void trade(std::int32_t count, game::FieldState& field);
    void refresh();  // 지금 탭의 줄을 다시 읽고 커서를 맞춰요

    engine::SdlAudio& audio_;
    ItemSetup& items_;
    game::HeroProgress& progress_;
    std::filesystem::path content_root_;
    std::optional<game::ShopCounter> counter_;  // 연 상점 (닫힌 뒤에도 창이 사라질 때까지 남아요)
    game::ShopScreen screen_;
    std::vector<game::ShopRow> rows_;           // 지금 탭의 줄들
    ShopView view_;
};

}  // namespace wind::client
