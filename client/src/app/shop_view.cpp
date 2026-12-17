// 이 파일은 무엇을 하나요?
// 상점 창 그리기. 자리·색·시간 값의 이유는 docs/VISUALS.md "Shop window" 절에 있어요.

#include "app/shop_view.hpp"

#include "app/item_setup.hpp"
#include "app/item_text.hpp"
#include "app/menu_page.hpp"
#include "app/ui_text.hpp"
#include "engine/render/renderer.hpp"
#include "engine/tween/easing.hpp"
#include "engine/ui/ui_painter.hpp"
#include "game/presentation/rarity_color.hpp"
#include "game/progression/hero_progress.hpp"
#include "game/ui/shop_screen.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <numbers>
#include <string_view>
#include <utility>

namespace wind::client {
namespace {

constexpr float kAppearSeconds = 0.2f;    // 창이 나타나는 시간 (명세 6.9: 0.15~0.25초)
constexpr float kPageSeconds = 0.12f;     // 탭을 바꾼 뒤 내용이 나타나는 시간 (일시정지 메뉴와 같아요)
constexpr float kRise = 12.0f;            // 아래에서 올라오는 거리 (픽셀)
constexpr float kPadding = 14.0f;
constexpr float kListWidth = 222.0f;
constexpr float kDetailWidth = 176.0f;
constexpr float kColumnGap = 16.0f;
constexpr float kContentWidth = kListWidth + kColumnGap + kDetailWidth;
constexpr float kRow = 20.0f;             // 목록 한 줄 높이 (아이콘 16 + 위아래 2)
constexpr float kTabWidth = 56.0f;
constexpr float kCounterLines = 2.5f;     // 개수 고르기 자리 높이 (줄 수)
constexpr float kFlashSeconds = 0.45f;    // 거래한 줄이 반짝이는 시간
constexpr float kShakeSeconds = 0.3f;     // 안 될 때 흔들리는 시간
constexpr float kShakePixels = 3.0f;
constexpr engine::Color kRule{90, 96, 112, 160};       // 탭 아래·가운데 가는 줄
constexpr engine::Color kFlash{255, 226, 150, 255};    // 거래한 줄 (밝은 금빛)
constexpr engine::Color kScrollBar{255, 233, 168, 120};
constexpr std::array<std::string_view, game::kShopTabCount> kTabLabels{"사기", "팔기"};

float eased(float t) {
    return engine::ease(engine::Ease::OutCubic, t);
}

}  // namespace

void ShopView::show(std::string title) {
    title_ = std::move(title);
    message_.clear();
    runes_ = {};
    page_ = 1.0f;
    shown_tab_ = game::ShopTab::Buy;
}

void ShopView::announce(std::string message, bool good) {
    message_ = std::move(message);
    message_good_ = good;
    message_seconds_ = 0.0f;
}

void ShopView::update(float dt_seconds, const game::ShopScreen& screen) {
    const float step = dt_seconds / kAppearSeconds;
    appear_ = std::clamp(appear_ + (screen.is_open() ? step : -step), 0.0f, 1.0f);
    if (screen.tab() != shown_tab_) {
        shown_tab_ = screen.tab();
        page_ = 0.0f;
    }
    page_ = std::min(1.0f, page_ + dt_seconds / kPageSeconds);
    message_seconds_ += dt_seconds;
    runes_.update(dt_seconds, progress_.runes());
}

void ShopView::draw(engine::UiPainter& painter, engine::Vec2 size, const game::ShopScreen& screen,
                    const std::vector<game::ShopRow>& rows) const {
    if (!visible()) return;
    const float line_h = painter.line_height(engine::FontStyle::Regular);
    const float alpha = eased(appear_);
    const Frame f{painter, screen, rows, alpha, alpha * eased(page_), line_h};
    const float body_h = kRow * static_cast<float>(game::ShopScreen::kVisibleRows);
    const float width = kContentWidth + kPadding * 2.0f;
    const float height = kPadding * 2.0f + line_h * 3.0f + 18.0f + body_h;  // 제목, 탭, 목록, 키 안내
    const engine::RectF panel{std::round((size.x - width) * 0.5f),
                              std::round((size.y - height) * 0.5f + kRise * (1.0f - alpha)), width, height};
    painter.panel(panel, alpha);
    const float x = panel.x + kPadding;
    float y = panel.y + kPadding;
    draw_header(f, {x, y, kContentWidth, line_h});
    y += line_h + 4.0f;
    draw_tabs(f, {x, y, kContentWidth, line_h + 2.0f});
    y += line_h + 8.0f;
    draw_list(f, {x, y, kListWidth, body_h});
    const float middle = x + kListWidth + kColumnGap * 0.5f;
    painter.renderer().fill_rect({std::round(middle), y, 1.0f, body_h}, engine::with_alpha(kRule, alpha));
    draw_details(f, {x + kListWidth + kColumnGap, y, kDetailWidth, body_h});
    y += body_h + 6.0f;
    const std::string_view hint = screen.counting() ? "←→ 1개씩 · ↑↓ 10개씩 · Enter 확인 · Esc 취소"
                                                     : "↑↓ 고르기 · Tab 사기/팔기 · Enter 거래 · Esc 나가기";
    ui_line(painter, {x, y, kContentWidth, line_h}, hint, painter.theme().text_dim, alpha, engine::TextAlign::Center);
}

void ShopView::draw_header(const Frame& f, engine::RectF box) const {
    const auto& theme = f.painter.theme();
    ui_line(f.painter, {box.x, box.y, kListWidth, box.h}, title_, theme.text_focused, f.alpha, engine::TextAlign::Left,
            engine::FontStyle::Bold);
    // 가진 룬: 오른쪽 끝. 쓰는 중이면 빨갛게 굴러 내려가요
    const std::string text = std::to_string(runes_.shown());
    const float text_w = f.painter.measure(engine::FontStyle::Bold, text) + 1.0f;
    const float text_x = std::round(box.x + box.w - text_w);
    ui_line(f.painter, {text_x, box.y, text_w, box.h}, text, runes_.losing() ? kMenuWarn : theme.text, f.alpha,
            engine::TextAlign::Left, engine::FontStyle::Bold);
    ui_rune(f.painter.renderer(), text_x - kUiRuneSize - 4.0f, box.y + std::floor(box.h * 0.5f), f.alpha);
    if (runes_.popup() == 0) return;
    // "+30" / "-40": 룬 왼쪽에 잠깐
    const std::string popup = std::format("{:+}", runes_.popup());
    ui_line(f.painter, {box.x + kListWidth, box.y, text_x - 18.0f - box.x - kListWidth, box.h}, popup,
            runes_.popup() > 0 ? kMenuGood : kMenuWarn, f.alpha * runes_.popup_alpha(), engine::TextAlign::Right);
}

void ShopView::draw_tabs(const Frame& f, engine::RectF box) const {
    auto& renderer = f.painter.renderer();
    const auto& theme = f.painter.theme();
    renderer.fill_rect({box.x, box.y + box.h, box.w, 1.0f}, engine::with_alpha(kRule, f.alpha));
    for (std::size_t i = 0; i < game::kShopTabCount; ++i) {
        const bool chosen = static_cast<std::size_t>(f.screen.tab()) == i;
        const engine::RectF cell{box.x + kTabWidth * static_cast<float>(i), box.y, kTabWidth, box.h - 2.0f};
        ui_line(f.painter, cell, kTabLabels[i], chosen ? theme.text_focused : theme.text_dim, f.alpha,
                engine::TextAlign::Center, chosen ? engine::FontStyle::Bold : engine::FontStyle::Regular);
        if (chosen) {  // 고른 탭 밑줄
            renderer.fill_rect({cell.x + 4.0f, box.y + box.h - 1.0f, cell.w - 8.0f, 2.0f},
                               engine::with_alpha(theme.text_focused, f.alpha));
        }
    }
}

void ShopView::draw_list(const Frame& f, engine::RectF box) const {
    if (f.rows.empty()) {
        ui_line(f.painter, {box.x + 4.0f, box.y + 4.0f, box.w - 8.0f, f.line_h}, "팔 수 있는 물건이 없어요",
                f.painter.theme().text_dim, f.page);
        return;
    }
    const std::size_t top = f.screen.top();
    const std::size_t end = std::min(f.rows.size(), top + game::ShopScreen::kVisibleRows);
    for (std::size_t i = top; i < end; ++i) {
        draw_row(f, {box.x, box.y + kRow * static_cast<float>(i - top), box.w - 6.0f, kRow}, f.rows[i], i == f.screen.row());
    }
    if (f.rows.size() <= game::ShopScreen::kVisibleRows) return;
    // 스크롤 막대: 전체 중 지금 보이는 부분
    const float total = static_cast<float>(f.rows.size());
    const float bar_h = std::round(box.h * static_cast<float>(game::ShopScreen::kVisibleRows) / total);
    const float bar_y = std::round(box.y + box.h * static_cast<float>(top) / total);
    f.painter.renderer().fill_rect({box.x + box.w - 3.0f, bar_y, 2.0f, bar_h}, engine::with_alpha(kScrollBar, f.page));
}

void ShopView::draw_row(const Frame& f, engine::RectF box, const game::ShopRow& row, bool focused) const {
    auto& renderer = f.painter.renderer();
    const auto& theme = f.painter.theme();
    if (focused) {
        renderer.fill_rect(box, engine::with_alpha(kMenuRowFocus, f.page));
        // 방금 거래한 줄: 금빛이 번쩍했다가 스르르
        const bool flashing = message_good_ && !message_.empty() && message_seconds_ < kFlashSeconds;
        if (flashing) renderer.fill_rect(box, engine::with_alpha(kFlash, f.page * 0.6f * (1.0f - message_seconds_ / kFlashSeconds)));
    }
    const float alpha = f.page * (row.learned ? kMenuDisabledAlpha : 1.0f);  // 이미 배운 마술은 흐리게
    const auto icons = row.kind == shop::StockKind::Spell ? spell_icons_ : item_icons_;
    ui_icon(renderer, icons, row.icon, {box.x + 3.0f, box.y + 2.0f}, alpha);
    const float text_y = box.y + std::round((box.h - f.line_h) * 0.5f) + 1.0f;
    const bool selling = f.screen.tab() == game::ShopTab::Sell;
    const std::string name = selling && row.owned > 1 ? std::format("{} ×{}", row.name, row.owned) : row.name;
    ui_line(f.painter, {box.x + 24.0f, text_y, box.w - 80.0f, f.line_h}, name,
            focused ? theme.text_focused : game::rarity_color(row.rarity), alpha);
    if (row.learned) {
        ui_line(f.painter, {box.x, text_y, box.w - 4.0f, f.line_h}, "배움", theme.text_dim, alpha, engine::TextAlign::Right);
        return;
    }
    // 값: 룬 마름모 + 숫자. 룬이 모자라면 빨갛게
    const std::string price = std::to_string(row.price);
    const float price_x = std::round(box.x + box.w - 4.0f - f.painter.measure(engine::FontStyle::Regular, price));
    const bool short_of_runes = !selling && progress_.runes() < row.price;
    ui_line(f.painter, {price_x, text_y, box.x + box.w - price_x, f.line_h}, price, short_of_runes ? kMenuWarn : theme.text,
            alpha);
    ui_rune(renderer, price_x - kUiRuneSize - 3.0f, text_y + std::floor(f.line_h * 0.5f), alpha);
}

void ShopView::draw_details(const Frame& f, engine::RectF box) const {
    const float counter_h = std::round(f.line_h * kCounterLines);
    draw_counter(f, {box.x, box.y + box.h - counter_h, box.w, counter_h});
    if (f.screen.row() >= f.rows.size()) return;
    const auto& theme = f.painter.theme();
    const auto& row = f.rows[f.screen.row()];
    float y = box.y;
    const auto line = [&](std::string_view text, engine::Color color, engine::FontStyle font = engine::FontStyle::Regular) {
        ui_line(f.painter, {box.x, y, box.w, f.line_h}, text, color, f.page, engine::TextAlign::Left, font);
        y += f.line_h;
    };
    line(row.name, game::rarity_color(row.rarity), engine::FontStyle::Bold);
    if (row.kind == shop::StockKind::Spell) {
        const auto* spell = items_.spells.find(row.id);
        if (spell == nullptr) return;
        const int intelligence = progress_.stats()[progression::StatId::Intelligence];
        const bool too_low = intelligence < spell->intelligence_required;
        line("마술 · " + spell_power_text(*spell), kMenuGood);
        line(spell_cost_text(*spell), theme.text);
        line(spell_need_text(*spell, intelligence), too_low ? kMenuWarn : theme.text);
        if (too_low && !row.learned) line("배울 수는 있지만 아직 못 써요", theme.text_dim);
        return;
    }
    const auto* item = items_.catalog.find(row.id);
    if (item == nullptr) return;
    // 무기는 무게(무거우면 빨갛게), 나머지는 종류와 효과
    if (const auto* weapon = items_.weapons.find(row.id)) {
        const auto load = progress_.derived(weapon->weight);
        line(weapon_text(*weapon, load.carry_weight, load.heavy), load.heavy ? kMenuWarn : theme.text_dim);
    } else {
        line(item_kind_text(*item), item->use ? kMenuGood : theme.text_dim);
    }
    if (f.screen.tab() == game::ShopTab::Buy) line(std::format("가진 개수 {}", row.owned), theme.text_dim);
    engine::TextStyle style;
    style.color = theme.text;
    style.max_lines = 4;
    f.painter.text({box.x, y + 3.0f, box.w, f.line_h * 4.0f}, item->description, style, f.page);
}

void ShopView::draw_counter(const Frame& f, engine::RectF box) const {
    const auto& theme = f.painter.theme();
    auto& renderer = f.painter.renderer();
    if (f.screen.counting() && f.screen.row() < f.rows.size()) {
        const auto& row = f.rows[f.screen.row()];
        const bool selling = f.screen.tab() == game::ShopTab::Sell;
        renderer.fill_rect(box, engine::with_alpha(kMenuRowFocus, f.alpha));
        ui_border(renderer, box, engine::with_alpha(theme.text_focused, f.alpha));
        const float y = box.y + std::round((box.h - f.line_h * 2.0f) * 0.5f);
        const bool single = row.max_count <= 1;  // 하나뿐이면 화살표 없이
        ui_line(f.painter, {box.x, y, box.w, f.line_h},
                single ? std::string("1개") : std::format("◀ {} ▶  / {}", f.screen.count(), row.max_count), theme.text_focused,
                f.alpha, engine::TextAlign::Center, engine::FontStyle::Bold);
        ui_line(f.painter, {box.x, y + f.line_h, box.w, f.line_h},
                std::format("{} 룬에 {}", row.price * f.screen.count(), selling ? "팔기" : "사기"), theme.text, f.alpha,
                engine::TextAlign::Center);
        return;
    }
    if (message_.empty()) return;
    // 거래 결과: 안 됐으면 좌우로 흔들리며 잦아들어요
    float shake = 0.0f;
    if (!message_good_ && message_seconds_ < kShakeSeconds) {
        const float left = 1.0f - message_seconds_ / kShakeSeconds;
        shake = std::round(std::sin(message_seconds_ * 8.0f * 2.0f * std::numbers::pi_v<float>) * kShakePixels * left);
    }
    engine::TextStyle style;
    style.color = message_good_ ? kMenuGood : kMenuWarn;
    style.align = engine::TextAlign::Center;
    style.max_lines = 2;
    f.painter.text({box.x + shake, box.y + 4.0f, box.w, f.line_h * 2.0f}, message_, style, f.alpha);
}

}  // namespace wind::client
