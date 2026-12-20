// 이 파일은 무엇을 하나요?
// 일시정지 메뉴 창, 탭 줄, 페이지 고르기, 시스템 탭, 키 안내를 그려요.
// 자리·색·시간 값의 이유는 docs/VISUALS.md "Pause menu" 절에 있어요.

#include "app/pause_menu_view.hpp"

#include "app/item_setup.hpp"
#include "app/menu_gear_page.hpp"
#include "app/menu_page.hpp"
#include "app/menu_quest_page.hpp"
#include "app/menu_spell_page.hpp"
#include "app/menu_stats_page.hpp"
#include "app/ui_text.hpp"
#include "engine/render/renderer.hpp"
#include "engine/tween/easing.hpp"
#include "engine/ui/ui_painter.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>

namespace wind::client {
namespace {

constexpr float kAppearSeconds = 0.18f;   // 나타나는 시간 (명세 6.9: 0.15~0.25초, 14c 가방 화면과 같아요)
constexpr float kTabFadeSeconds = 0.12f;  // 탭을 바꾼 뒤 페이지가 나타나는 시간
constexpr float kTabRise = 4.0f;          // 탭을 바꿀 때 페이지가 올라오는 거리 (픽셀)
constexpr float kSlidePixels = 12.0f;     // 왼쪽에서 미끄러져 들어오는 거리
constexpr float kLeft = 16.0f;            // 화면 왼쪽에서 창까지
constexpr float kPadding = 10.0f;         // 창 안쪽 여백
constexpr float kContentWidth = 222.0f;   // 페이지 너비 (탭 여섯 개의 글자가 모두 들어가는 폭)
constexpr float kTabGap = 6.0f;           // 탭 줄과 페이지 사이
constexpr float kSystemButton = 20.0f;    // 시스템 탭 버튼 높이
constexpr float kSystemButtonWidth = 120.0f;
constexpr float kConfirmButtonWidth = 90.0f;  // 확인 창 버튼 두 개 (90 + 8 + 90 = 188, 페이지 폭 안)
constexpr float kConfirmButtonGap = 8.0f;
constexpr engine::Color kTabLine{90, 96, 112, 160};  // 탭 줄 아래 가는 줄
constexpr engine::Color kLossColor{255, 150, 130, 255};  // "사라져요" 경고 (설정 화면 경고와 같은 옅은 빨강)

constexpr std::array<std::string_view, game::kMenuTabCount> kTabLabels{"가방", "장비", "마술", "능력치", "퀘스트", "시스템"};
constexpr std::array<std::string_view, game::kSystemItemCount> kSystemLabels{"설정", "타이틀로", "게임 끄기"};

// 탭마다 맨 아래 키 안내 (페이지 폭 안에 들어가게 짧게)
std::string_view hint_for(const game::PauseMenu& menu) {
    const game::MenuTab tab = menu.tab();
    if (menu.confirming()) return "←→ 고르기 · Esc 돌아가기";  // 나가기 확인 창
    if (tab == game::MenuTab::Bag) return "R 정렬 · 1~4 단축 칸 · Esc 닫기";  // 15f: Tab 안내 대신 단축 칸
    return "Tab 다음 탭 · Esc 닫기";
}

}  // namespace

PauseMenuView::PauseMenuView(engine::TextureHandle icons, engine::TextureHandle spell_icons)
    : bag_view_(icons), icons_(icons), spell_icons_(spell_icons) {}

void PauseMenuView::update(float dt_seconds, const game::PauseMenu& menu) {
    if (!menu.is_open()) {
        appear_ = 0.0f;  // 닫히면 다음에 다시 미끄러져 들어와요
        tab_fade_ = 1.0f;
        shown_tab_ = menu.tab();
        shown_confirm_ = false;
        return;
    }
    appear_ = std::min(1.0f, appear_ + dt_seconds / kAppearSeconds);
    // 탭이 바뀌었거나 확인 창이 뜨고 닫혔어요: 페이지를 새로 나타나게
    if (menu.tab() != shown_tab_ || menu.confirming() != shown_confirm_) {
        shown_tab_ = menu.tab();
        shown_confirm_ = menu.confirming();
        tab_fade_ = 0.0f;
    }
    tab_fade_ = std::min(1.0f, tab_fade_ + dt_seconds / kTabFadeSeconds);
}

void PauseMenuView::draw(engine::UiPainter& painter, engine::Vec2 screen, const game::PauseMenu& menu,
                         const ItemSetup& items, const game::HeroProgress& progress,
                         const game::QuestKeeper& quests) const {
    if (!menu.is_open()) return;
    const auto& theme = painter.theme();
    const float line_h = painter.line_height(engine::FontStyle::Regular);
    // 창 크기는 가방 페이지(가장 큰 페이지)에 맞춰 늘 같아요: 탭을 바꿔도 창이 출렁이지 않게
    const float page_h = BagScreenView::size(painter, items.bag).y;
    const float width = kPadding * 2.0f + kContentWidth;
    const float height = kPadding * 2.0f + line_h + 2.0f + kTabGap + page_h + 6.0f + line_h;
    const float eased = engine::ease(engine::Ease::OutCubic, appear_);  // 빨리 들어오다 사뿐히 멈춰요
    const engine::RectF rect{std::round(kLeft - kSlidePixels * (1.0f - eased)), std::round((screen.y - height) * 0.5f),
                             width, height};
    painter.panel(rect, eased);
    const float x = rect.x + kPadding;
    float y = rect.y + kPadding;
    // 1) 탭 줄
    draw_tabs(painter, {x, y, kContentWidth, line_h + 2.0f}, menu.tab(), eased);
    y += line_h + 2.0f + kTabGap;
    // 2) 페이지: 탭을 바꾸면 살짝 올라오며 나타나요
    const float fade = engine::ease(engine::Ease::OutCubic, tab_fade_);
    const float alpha = eased * fade;
    const float rise = std::round(kTabRise * (1.0f - fade));
    const MenuPage page{painter, {x, y + rise, kContentWidth, page_h}, alpha, items, progress, icons_, spell_icons_};
    switch (menu.tab()) {
        case game::MenuTab::Bag: {
            const float bag_w = BagScreenView::size(painter, items.bag).x;
            const engine::Vec2 origin{std::round(x + (kContentWidth - bag_w) * 0.5f), y + rise};  // 칸 묶음은 가운데에
            bag_view_.draw(painter, origin, alpha, appear_ >= 1.0f && tab_fade_ >= 1.0f, menu.bag_screen(), items.bag,
                           items.catalog);
            break;
        }
        case game::MenuTab::Gear: draw_gear_page(page, menu.gear_row()); break;
        case game::MenuTab::Spells: draw_spell_page(page, menu.spell_row()); break;
        case game::MenuTab::Stats: draw_stats_page(page); break;
        case game::MenuTab::Quests: draw_quest_page(page, quests, menu.quest_row()); break;
        case game::MenuTab::System: draw_system(page, menu); break;
    }
    y += page_h + 6.0f;
    // 3) 키 안내
    ui_line(painter, {x, y, kContentWidth, line_h}, hint_for(menu), theme.text_dim, eased,
            engine::TextAlign::Center);
}

void PauseMenuView::draw_tabs(engine::UiPainter& painter, engine::RectF row, game::MenuTab tab, float alpha) const {
    auto& renderer = painter.renderer();
    const auto& theme = painter.theme();
    // 칸 너비 = 굵은 글자 너비 + 똑같이 나눈 남는 자리. 두 글자와 세 글자 탭이 섞여서 똑같은 칸이면 긴 글이 잘려요 (18d)
    std::array<float, game::kMenuTabCount> widths{};
    float spare = row.w;
    for (std::size_t i = 0; i < widths.size(); ++i) {
        widths[i] = std::ceil(painter.measure(engine::FontStyle::Bold, kTabLabels[i])) + 1.0f;
        spare -= widths[i];
    }
    const float extra = std::max(0.0f, std::floor(spare / static_cast<float>(widths.size())));
    float x = row.x;
    renderer.fill_rect({row.x, row.y + row.h, row.w, 1.0f}, engine::with_alpha(kTabLine, alpha));  // 탭 줄 아래 가는 줄
    for (std::size_t i = 0; i < game::kMenuTabCount; ++i) {
        const bool chosen = static_cast<game::MenuTab>(i) == tab;
        const engine::RectF cell{x, row.y, widths[i] + extra, row.h - 2.0f};
        x += cell.w;
        ui_line(painter, cell, kTabLabels[i], chosen ? theme.text_focused : theme.text_dim, alpha, engine::TextAlign::Center,
                chosen ? engine::FontStyle::Bold : engine::FontStyle::Regular);
        if (chosen) {  // 고른 탭 밑줄 (금빛 2픽셀, 가는 줄 위에 겹쳐요)
            renderer.fill_rect({cell.x + 2.0f, row.y + row.h - 1.0f, cell.w - 4.0f, 2.0f},
                               engine::with_alpha(theme.text_focused, alpha));
        }
    }
}

void PauseMenuView::draw_system(const MenuPage& page, const game::PauseMenu& menu) {
    if (menu.confirming()) {
        draw_confirm(page, menu);
        return;
    }
    const game::SystemItem focused = menu.system_item();
    const auto& theme = page.painter.theme();
    const float line_h = page.painter.line_height(engine::FontStyle::Regular);
    float y = page.box.y + 4.0f;
    for (std::size_t i = 0; i < game::kSystemItemCount; ++i) {
        const auto item = static_cast<game::SystemItem>(i);
        const bool enabled = game::PauseMenu::system_enabled(item);
        const engine::RectF button{std::round(page.box.x + (page.box.w - kSystemButtonWidth) * 0.5f), y,
                                   kSystemButtonWidth, kSystemButton};
        page.painter.button(button, kSystemLabels[i], enabled && item == focused,
                            page.alpha * (enabled ? 1.0f : kMenuDisabledAlpha));
        y += kSystemButton + 4.0f;
    }
    y += 6.0f;
    // 저장 안내 (명세 13.1 "저장 안내"): 저장은 쿠션에서만 해요 (명세 12.3)
    ui_line(page.painter, {page.box.x, y, page.box.w, line_h}, "저장은 캣닢 쿠션에서 해요", theme.text_dim, page.alpha,
            engine::TextAlign::Center);
    ui_line(page.painter, {page.box.x, y + line_h, page.box.w, line_h}, "타이틀로는 저장하지 않아요", theme.text_dim,
            page.alpha, engine::TextAlign::Center);
}

void PauseMenuView::draw_confirm(const MenuPage& page, const game::PauseMenu& menu) {
    const auto& theme = page.painter.theme();
    const float line_h = page.painter.line_height(engine::FontStyle::Regular);
    const bool quit = menu.system_item() == game::SystemItem::Quit;  // 무엇을 묻나요 (게임 끄기 / 타이틀로)
    const engine::RectF box = page.box;
    float y = box.y + 4.0f;
    // 질문 (굵게) → 무엇을 잃는지 (옅은 빨강) → 어디서 저장하는지 (흐리게)
    ui_line(page.painter, {box.x, y, box.w, line_h}, quit ? "게임을 끌까요?" : "타이틀로 갈까요?", theme.text,
            page.alpha, engine::TextAlign::Center, engine::FontStyle::Bold);
    y += line_h + 4.0f;
    ui_line(page.painter, {box.x, y, box.w, line_h}, "저장하지 않은 진행은 사라져요", kLossColor, page.alpha,
            engine::TextAlign::Center);
    y += line_h;
    ui_line(page.painter, {box.x, y, box.w, line_h}, "저장은 캣닢 쿠션에서 해요", theme.text_dim, page.alpha,
            engine::TextAlign::Center);
    y += line_h + 8.0f;
    // 버튼 두 개: 왼쪽 나가기, 오른쪽 돌아가기 (가운데 맞춤)
    const float left = std::round(box.x + (box.w - kConfirmButtonWidth * 2.0f - kConfirmButtonGap) * 0.5f);
    page.painter.button({left, y, kConfirmButtonWidth, kSystemButton}, quit ? "게임 끄기" : "타이틀로",
                        menu.confirm_leave_focused(), page.alpha);
    page.painter.button({left + kConfirmButtonWidth + kConfirmButtonGap, y, kConfirmButtonWidth, kSystemButton},
                        "돌아가기", !menu.confirm_leave_focused(), page.alpha);
}

}  // namespace wind::client
