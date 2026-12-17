#pragma once

// 이 파일은 무엇을 하나요?
// 상점 창을 그려요. (명세 6.9, 11.3, 18b) 생각은 game::ShopScreen, 줄 내용은 game::ShopCounter가 하고, 여기는 보여 주기만 해요.
// - 위: 상점 이름과 가진 룬(거래하면 숫자가 굴러가요), 사기·팔기 탭
// - 왼쪽: 물건 목록 여덟 줄 (아이콘, 이름, 값). 살 수 없는 값은 빨갛게, 배운 마술은 흐리게 "배움"
// - 오른쪽: 고른 물건의 종류·효과·설명·가진 개수, 그 아래 개수 고르기 또는 거래 결과 한 줄
// - 거래하면 그 줄이 금빛으로 반짝이고, 안 되면 결과 줄이 빨갛게 흔들려요

#include "engine/core/math.hpp"
#include "engine/render/render_types.hpp"
#include "game/shop/shop_counter.hpp"
#include "game/ui/rune_counter.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace wind::engine {
class UiPainter;
}
namespace wind::game {
class HeroProgress;
class ShopScreen;
}  // namespace wind::game

namespace wind::client {

struct ItemSetup;

class ShopView {
public:
    ShopView(const ItemSetup& items, const game::HeroProgress& progress, engine::TextureHandle item_icons,
             engine::TextureHandle spell_icons)
        : items_(items), progress_(progress), item_icons_(item_icons), spell_icons_(spell_icons) {}

    void show(std::string title);  // 새로 열기: 결과 줄을 비우고 룬 숫자를 처음부터
    // 거래 결과 한 줄을 띄워요. good이면 금빛 반짝, 아니면 빨갛게 흔들흔들
    void announce(std::string message, bool good);
    void clear_message() { message_.clear(); }
    void update(float dt_seconds, const game::ShopScreen& screen);
    void draw(engine::UiPainter& painter, engine::Vec2 size, const game::ShopScreen& screen,
              const std::vector<game::ShopRow>& rows) const;

    // 창이 조금이라도 보이나요? (이동안 HUD를 숨겨요)
    [[nodiscard]] bool visible() const { return appear_ > 0.0f; }

private:
    // 한 장을 그리는 동안 함께 쓰는 것
    struct Frame {
        engine::UiPainter& painter;
        const game::ShopScreen& screen;
        const std::vector<game::ShopRow>& rows;
        float alpha;   // 창 투명도
        float page;    // 탭을 바꾼 뒤 내용이 나타나는 정도 × 창 투명도
        float line_h;  // 글자 한 줄 높이
    };
    void draw_header(const Frame& f, engine::RectF box) const;
    void draw_tabs(const Frame& f, engine::RectF box) const;
    void draw_list(const Frame& f, engine::RectF box) const;
    void draw_row(const Frame& f, engine::RectF box, const game::ShopRow& row, bool focused) const;
    void draw_details(const Frame& f, engine::RectF box) const;
    // 개수 고르기 (◀ 3 ▶, 합계) 또는 거래 결과 한 줄
    void draw_counter(const Frame& f, engine::RectF box) const;

    const ItemSetup& items_;
    const game::HeroProgress& progress_;
    engine::TextureHandle item_icons_;
    engine::TextureHandle spell_icons_;
    std::string title_;
    std::string message_;
    bool message_good_ = true;
    float message_seconds_ = 0.0f;  // 결과가 뜬 뒤 흐른 시간 (반짝·흔들기)
    float appear_ = 0.0f;           // 0 = 숨음, 1 = 다 나타남
    float page_ = 1.0f;             // 탭을 바꾼 뒤 0 -> 1
    game::ShopTab shown_tab_ = game::ShopTab::Buy;
    game::RuneCounter runes_;       // 룬 숫자 굴리기 (HUD와 같은 움직임)
};

}  // namespace wind::client
