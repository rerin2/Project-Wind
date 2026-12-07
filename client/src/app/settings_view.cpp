// 이 파일은 무엇을 하나요?
// 설정 화면 그리기: 첫 화면 줄들, 키 설정 표, 버릴까요 창, 짧은 알림. (17b)

#include "app/settings_view.hpp"

#include "app/ui_text.hpp"
#include "engine/input/key_names.hpp"
#include "engine/render/renderer.hpp"
#include "engine/tween/easing.hpp"
#include "engine/ui/ui_painter.hpp"
#include "game/ui/settings_menu.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <string>

namespace wind::client {
namespace {

using Row = game::SettingsMenu::Row;

constexpr float kPadding = 12.0f;
constexpr float kMainWidth = 340.0f;     // 첫 화면 창 너비
constexpr float kKeysWidth = 404.0f;     // 키 설정 창 너비 (이름 칸 + 키 세 칸)
constexpr float kRowHeight = 16.0f;      // 줄 높이 (글 한 줄 + 여백)
constexpr float kGroupGap = 6.0f;        // 묶음(화면·접근성·소리·버튼) 사이 틈
constexpr float kKeyRowHeight = 15.0f;   // 키 표 줄 높이 (16줄이 화면에 들어가게)
constexpr float kKeyLabelWidth = 116.0f; // 키 표 동작 이름 칸
constexpr float kKeyCellGap = 4.0f;      // 키 칸 사이
constexpr float kAppearSeconds = 0.18f;  // 나타나기 (명세 6.9: 0.15~0.25초)
constexpr float kAppearRise = 8.0f;      // 나타나며 올라오는 거리
constexpr float kToastSeconds = 1.5f;    // 알림 보이는 시간
constexpr float kToastFade = 0.4f;       // 알림이 사라지는 마지막 시간
constexpr float kShakeSeconds = 0.3f;    // 거절 흔들림
constexpr float kShakePixels = 3.0f;
constexpr float kShakeWaves = 3.0f;
constexpr float kBlinkPeriod = 0.8f;     // "키 입력…" 깜빡임 한 번
constexpr float kDisabledAlpha = 0.4f;
constexpr float kFocusFillAlpha = 0.16f; // 고른 줄 바탕 진하기
constexpr float kConfirmWidth = 250.0f;
constexpr float kConfirmHeight = 72.0f;
constexpr engine::Color kTitleColor{255, 233, 168, 255};    // 창 제목 (옅은 금빛)
constexpr engine::Color kChangedColor{255, 205, 110, 255};  // 적용 안 한 값 (진한 금빛)
constexpr engine::Color kWarnColor{255, 150, 130, 255};     // 키가 하나도 없는 동작 (옅은 빨강)
constexpr engine::Color kCellColor{0, 0, 0, 90};            // 키 칸 바탕

// 묶음이 끝나는 줄 (그 아래에 틈)
bool ends_group(Row row) {
    return row == Row::FrameLimit || row == Row::Flash || row == Row::EffectsVolume || row == Row::Keys;
}

// 줄 값의 글 ("창", "×2 (1280×720)", "80%" 등). 값 줄이 아니면 빈 글
std::string value_text(Row row, const game::GameSettings& s) {
    switch (row) {
        case Row::WindowMode: return s.window_mode == game::WindowMode::Fullscreen ? "전체 화면" : "창";
        case Row::WindowScale:
            return std::format("×{} ({}×{})", s.window_scale, 640 * s.window_scale, 360 * s.window_scale);
        case Row::VSync: return s.vsync ? "켜기" : "끄기";
        case Row::FrameLimit: return s.frame_limit == 0 ? "제한 없음" : std::format("{}", s.frame_limit);
        case Row::Shake: return std::format("{}%", s.shake_percent);
        case Row::Flash: return std::format("{}%", s.flash_percent);
        case Row::MasterVolume: return std::format("{}%", s.master_volume);
        case Row::MusicVolume: return std::format("{}%", s.music_volume);
        case Row::EffectsVolume: return std::format("{}%", s.effects_volume);
        case Row::Keys: return "▶";
        default: return {};
    }
}

// 거절 흔들림 (사인 곡선이 점점 작아져요)
float shake_offset(float left) {
    const float t = left / kShakeSeconds;  // 1 → 0
    return kShakePixels * t * std::sin((1.0f - t) * kShakeWaves * 2.0f * 3.14159265f);
}

}  // namespace

void SettingsView::reset(const game::SettingsMenu& menu) {
    seconds_ = 0.0f;
    toast_left_ = 0.0f;
    shake_left_ = 0.0f;
    seen_applied_ = menu.applied_count();
    seen_swapped_ = menu.sheet().swapped_count();
    seen_refused_ = menu.sheet().refused_count();
}

void SettingsView::update(float dt_seconds, const game::SettingsMenu& menu) {
    const float dt = std::max(dt_seconds, 0.0f);
    seconds_ += dt;
    toast_left_ = std::max(toast_left_ - dt, 0.0f);
    shake_left_ = std::max(shake_left_ - dt, 0.0f);
    // 횟수가 늘었으면 새 일이 생겼어요
    if (menu.applied_count() != seen_applied_) {
        seen_applied_ = menu.applied_count();
        toast_left_ = kToastSeconds;
        toast_swap_ = false;
    }
    if (menu.sheet().swapped_count() != seen_swapped_) {
        seen_swapped_ = menu.sheet().swapped_count();
        toast_left_ = kToastSeconds;
        toast_swap_ = true;
    }
    if (menu.sheet().refused_count() != seen_refused_) {
        seen_refused_ = menu.sheet().refused_count();
        shake_left_ = kShakeSeconds;
    }
}

void SettingsView::draw(engine::UiPainter& painter, engine::Vec2 screen, const game::SettingsMenu& menu) const {
    const float line_h = painter.line_height(engine::FontStyle::Regular);
    const bool keys = menu.page() == game::SettingsMenu::Page::Keys;
    // 창 크기: 줄 수에 맞춰요
    float height = kPadding * 2.0f + line_h + 6.0f;
    if (keys) {
        height += kKeyRowHeight * static_cast<float>(game::kRebindableCount);
    } else {
        height += kRowHeight * static_cast<float>(game::SettingsMenu::kRowCount) + kGroupGap * 4.0f;
    }
    const float width = keys ? kKeysWidth : kMainWidth;
    // 나타나기: 아래에서 살짝 올라오며 진해져요
    const float appear = engine::ease(engine::Ease::OutCubic, std::clamp(seconds_ / kAppearSeconds, 0.0f, 1.0f));
    const engine::RectF panel{std::round((screen.x - width) * 0.5f + shake_offset(shake_left_)),
                              std::round((screen.y - height) * 0.5f - 10.0f + kAppearRise * (1.0f - appear)), width,
                              height};
    painter.panel(panel, appear);
    if (appear < 1.0f) return;  // 글은 다 나타난 뒤에
    if (keys) {
        draw_keys(painter, panel, menu);
    } else {
        draw_main(painter, panel, menu);
    }
    draw_toast(painter, panel);
    if (menu.page() == game::SettingsMenu::Page::ConfirmDiscard) draw_confirm(painter, screen);
}

void SettingsView::draw_main(engine::UiPainter& painter, engine::RectF panel, const game::SettingsMenu& menu) const {
    const auto& theme = painter.theme();
    const float line_h = painter.line_height(engine::FontStyle::Regular);
    const float x = panel.x + kPadding;
    const float w = panel.w - kPadding * 2.0f;
    ui_line(painter, {x, panel.y + kPadding, w, line_h}, "설정", kTitleColor, 1.0f, engine::TextAlign::Left,
            engine::FontStyle::Bold);
    if (menu.changed()) {  // 적용 안 한 변경이 있으면 제목 줄 오른쪽에 알려요
        ui_line(painter, {x, panel.y + kPadding, w, line_h}, "• 적용하지 않은 변경", kChangedColor, 1.0f,
                engine::TextAlign::Right);
    }
    float y = panel.y + kPadding + line_h + 6.0f;
    const bool on_main = menu.page() == game::SettingsMenu::Page::Main;
    for (std::size_t i = 0; i < game::SettingsMenu::kRowCount; ++i) {
        const auto row = static_cast<Row>(i);
        const bool focused = on_main && row == menu.current();
        const float alpha = menu.enabled(row) ? 1.0f : kDisabledAlpha;
        const engine::RectF box{x, y, w, kRowHeight};
        if (focused) {  // 고른 줄: 옅은 금빛 바탕과 테두리
            painter.renderer().fill_rect(box, engine::with_alpha(theme.text_focused, kFocusFillAlpha));
            ui_border(painter.renderer(), box, theme.text_focused);
        }
        const float ty = y + (kRowHeight - line_h) * 0.5f;
        const bool action = row == Row::Defaults || row == Row::Apply || row == Row::Cancel;
        ui_line(painter, {x + 6.0f, ty, w - 12.0f, line_h}, game::SettingsMenu::label(row),
                focused ? theme.text_focused : theme.text, alpha, action ? engine::TextAlign::Center
                                                                          : engine::TextAlign::Left);
        // 값: 적용 안 한 값은 진한 금빛, 고른 값 줄은 ◀ ▶
        std::string value = value_text(row, menu.draft());
        if (!value.empty()) {
            const bool changed = value != value_text(row, menu.applied());
            if (focused && game::SettingsMenu::is_value_row(row)) value = "◀ " + value + " ▶";
            ui_line(painter, {x + 6.0f, ty, w - 12.0f, line_h}, value,
                    changed ? kChangedColor : (focused ? theme.text_focused : theme.text_dim), alpha,
                    engine::TextAlign::Right);
        }
        y += kRowHeight + (ends_group(row) ? kGroupGap : 0.0f);
    }
    // 아래 안내: 볼륨 줄이면 소리가 아직 없다는 것도
    const Row cur = menu.current();
    const bool volume = cur == Row::MasterVolume || cur == Row::MusicVolume || cur == Row::EffectsVolume;
    const char* hint = volume ? "소리는 오디오 단계부터 들려요 · 값은 지금 저장돼요"
                              : "↑↓ 고르기 · ←→ 바꾸기 · Enter 정하기 · Esc 닫기";
    ui_line(painter, {panel.x, panel.y + panel.h + 4.0f, panel.w, line_h}, hint, theme.text_dim, 1.0f,
            engine::TextAlign::Center);
}

void SettingsView::draw_keys(engine::UiPainter& painter, engine::RectF panel, const game::SettingsMenu& menu) const {
    const auto& theme = painter.theme();
    const float line_h = painter.line_height(engine::FontStyle::Regular);
    const auto& sheet = menu.sheet();
    const auto& keys = menu.draft().keys;
    const float x = panel.x + kPadding;
    const float w = panel.w - kPadding * 2.0f;
    ui_line(painter, {x, panel.y + kPadding, w, line_h}, "키 설정", kTitleColor, 1.0f, engine::TextAlign::Left,
            engine::FontStyle::Bold);
    ui_line(painter, {x, panel.y + kPadding, w, line_h}, "Esc·Enter·F키는 바꿀 수 없어요", theme.text_dim, 1.0f,
            engine::TextAlign::Right);
    const float cell_w = (w - kKeyLabelWidth - kKeyCellGap * static_cast<float>(game::kKeysPerAction)) /
                         static_cast<float>(game::kKeysPerAction);
    const bool blink_on = std::fmod(seconds_, kBlinkPeriod) < kBlinkPeriod * 0.5f;
    float y = panel.y + kPadding + line_h + 6.0f;
    for (std::size_t row = 0; row < game::kRebindableCount; ++row) {
        const float ty = y + (kKeyRowHeight - line_h) * 0.5f;
        const bool row_focused = row == sheet.row();
        // 키가 하나도 없는 동작은 빨갛게 (그 동작을 할 수 없어요)
        const engine::Color label_color =
            keys.empty(row) ? kWarnColor : (row_focused ? theme.text_focused : theme.text);
        ui_line(painter, {x, ty, kKeyLabelWidth - 4.0f, line_h}, game::KeyBindingSet::label(row), label_color);
        for (std::size_t slot = 0; slot < game::kKeysPerAction; ++slot) {
            const engine::RectF cell{x + kKeyLabelWidth + (cell_w + kKeyCellGap) * static_cast<float>(slot), y + 1.0f,
                                     cell_w, kKeyRowHeight - 2.0f};
            const bool focused = row_focused && slot == sheet.slot();
            painter.renderer().fill_rect(cell, kCellColor);
            if (focused) ui_border(painter.renderer(), cell, theme.text_focused);
            const engine::Key key = keys.key(row, slot);
            std::string text = key == engine::Key::Unknown ? std::string("-") : std::string(engine::key_label(key));
            engine::Color color = key == engine::Key::Unknown ? theme.text_dim : theme.text;
            if (focused && sheet.waiting()) {  // 누를 키를 기다려요: 깜빡이는 안내
                text = blink_on ? "키 입력…" : "";
                color = kChangedColor;
            } else if (focused) {
                color = theme.text_focused;
            }
            ui_line(painter, {cell.x, ty, cell.w, line_h}, text, color, 1.0f, engine::TextAlign::Center);
        }
        y += kKeyRowHeight;
    }
    const char* hint = sheet.waiting() ? "바꿀 키를 누르세요 · Esc 그만두기 · Backspace 비우기"
                                       : "Enter 바꾸기 · Backspace 비우기 · Esc 뒤로";
    ui_line(painter, {panel.x, panel.y + panel.h + 4.0f, panel.w, line_h}, hint, theme.text_dim, 1.0f,
            engine::TextAlign::Center);
}

void SettingsView::draw_confirm(engine::UiPainter& painter, engine::Vec2 screen) const {
    const auto& theme = painter.theme();
    const float line_h = painter.line_height(engine::FontStyle::Regular);
    const engine::RectF box{std::round((screen.x - kConfirmWidth) * 0.5f), std::round((screen.y - kConfirmHeight) * 0.5f),
                            kConfirmWidth, kConfirmHeight};
    painter.panel(box);
    const float x = box.x + kPadding;
    const float w = box.w - kPadding * 2.0f;
    ui_line(painter, {x, box.y + kPadding, w, line_h}, "적용하지 않은 변경이 있어요", kTitleColor, 1.0f,
            engine::TextAlign::Center, engine::FontStyle::Bold);
    ui_line(painter, {x, box.y + kPadding + line_h * 1.2f, w, line_h}, "바꾼 것을 버리고 닫을까요?", theme.text, 1.0f,
            engine::TextAlign::Center);
    ui_line(painter, {x, box.y + kPadding + line_h * 2.5f, w, line_h}, "Enter 버리기 · Esc 돌아가기", theme.text_dim,
            1.0f, engine::TextAlign::Center);
}

void SettingsView::draw_toast(engine::UiPainter& painter, engine::RectF panel) const {
    if (toast_left_ <= 0.0f) return;
    const float line_h = painter.line_height(engine::FontStyle::Regular);
    const float alpha = std::clamp(toast_left_ / kToastFade, 0.0f, 1.0f);  // 마지막 0.4초 동안 흐려져요
    ui_line(painter, {panel.x, panel.y - line_h - 4.0f, panel.w, line_h},
            toast_swap_ ? "두 칸의 키를 맞바꿨어요" : "적용했어요", kChangedColor, alpha, engine::TextAlign::Center,
            engine::FontStyle::Bold);
}

}  // namespace wind::client
