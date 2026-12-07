// 이 파일은 무엇을 하나요?
// 슬롯 고르기 화면 그리기예요 (slot_list_view.hpp 설명 참고).

#include "app/slot_list_view.hpp"

#include "app/ui_text.hpp"
#include "engine/render/renderer.hpp"
#include "engine/tween/easing.hpp"
#include "engine/ui/ui_painter.hpp"
#include "game/ui/slot_picker.hpp"

#include <algorithm>
#include <cmath>
#include <format>

namespace wind::client {
namespace {

using State = game::SlotSummary::State;

constexpr float kPanelWidth = 380.0f;
constexpr float kPanelY = 108.0f;          // 창 윗줄 (로고 줄 아래)
constexpr float kPadding = 12.0f;
constexpr float kRowHeight = 40.0f;        // 슬롯 한 줄 (글 두 줄 + 여백)
constexpr float kRowGap = 6.0f;
constexpr float kSlotLabelWidth = 52.0f;   // 왼쪽 "슬롯 1" 칸
constexpr float kAppearSeconds = 0.22f;    // 창이 나타나는 시간 (명세 6.9: 0.15~0.25초)
constexpr float kAppearScale = 0.06f;      // 나타날 때 이만큼 작은 데서 커져요 (6%)
constexpr float kShakeSeconds = 0.3f;      // 거절 흔들림 시간
constexpr float kShakePixels = 4.0f;       // 흔들림 폭
constexpr float kShakeWaves = 3.0f;        // 흔들림 동안 좌우로 몇 번
constexpr float kDisabledAlpha = 0.45f;
constexpr engine::Color kWarnColor{255, 150, 130, 255};   // 손상·새 버전 (옅은 빨강)
constexpr engine::Color kTitleColor{255, 233, 168, 255};  // 창 제목 (옅은 금빛)
constexpr float kConfirmWidth = 260.0f;
constexpr float kConfirmHeight = 84.0f;

// 플레이 시간 "1:05" (시:분)
std::string play_time_text(double seconds) {
    const auto minutes = static_cast<long long>(std::max(seconds, 0.0) / 60.0);
    return std::format("{}:{:02}", minutes / 60, minutes % 60);
}

}  // namespace

void SlotListView::update(float dt_seconds, const game::SlotPicker& picker) {
    if (picker.denied_count() != seen_denied_) {
        seen_denied_ = picker.denied_count();
        shake_left_ = kShakeSeconds;  // 새로 거절했어요: 흔들기 시작
    }
    shake_left_ = std::max(shake_left_ - std::max(dt_seconds, 0.0f), 0.0f);
}

void SlotListView::draw(engine::UiPainter& painter, engine::Vec2 screen, const game::SlotPicker& picker,
                        float page_seconds) const {
    const auto& theme = painter.theme();
    const float line_h = painter.line_height(engine::FontStyle::Regular);
    // 나타나기: 진하기와 크기가 함께 (작은 데서 "톡")
    const float appear = std::clamp(page_seconds / kAppearSeconds, 0.0f, 1.0f);
    const float alpha = engine::ease(engine::Ease::OutQuad, appear);
    const float scale = 1.0f - kAppearScale * (1.0f - engine::ease(engine::Ease::OutBack, appear));
    // 거절 흔들림: 사인 곡선이 점점 작아져요
    const float shake_t = shake_left_ / kShakeSeconds;  // 1 → 0
    const float shake = kShakePixels * shake_t *
                        std::sin((1.0f - shake_t) * kShakeWaves * 2.0f * 3.14159265f);
    const float height = kPadding * 2.0f + line_h * 1.5f + (kRowHeight + kRowGap) * 3.0f - kRowGap;
    const float w = std::round(kPanelWidth * scale);
    const float h = std::round(height * scale);
    const engine::RectF panel{std::round((screen.x - w) * 0.5f + shake), std::round(kPanelY + (height - h) * 0.5f), w,
                              h};
    painter.panel(panel, alpha);
    if (appear < 1.0f) return;  // 글은 창이 다 펴진 뒤에 (작아진 창에서 글이 밀려 보이지 않게)

    // 제목
    const float x = panel.x + kPadding;
    const float inner_w = panel.w - kPadding * 2.0f;
    const bool new_game = picker.purpose() == game::SlotPicker::Purpose::NewGame;
    ui_line(painter, {x, panel.y + kPadding, inner_w, line_h}, new_game ? "새 게임 · 슬롯 고르기" : "이어하기",
            kTitleColor, alpha, engine::TextAlign::Left, engine::FontStyle::Bold);
    // 슬롯 세 줄
    float y = panel.y + kPadding + line_h * 1.5f;
    for (std::size_t row = 0; row < picker.slots().size(); ++row) {
        const auto& slot = picker.slots()[row];
        const bool focused = row == picker.cursor();
        const float row_alpha = alpha * (picker.selectable(row) ? 1.0f : kDisabledAlpha);
        const engine::RectF box{x, y, inner_w, kRowHeight};
        painter.button(box, "", focused, row_alpha);  // 줄 바탕 (고른 줄은 금빛 테두리)
        const float tx = box.x + 8.0f;
        const float ty = box.y + (kRowHeight - line_h * 2.0f) * 0.5f;  // 글 두 줄을 세로 가운데로
        ui_line(painter, {tx, ty, kSlotLabelWidth, line_h}, std::format("슬롯 {}", slot.slot),
                focused ? theme.text_focused : theme.text_dim, row_alpha);
        const float cx = tx + kSlotLabelWidth;
        const float cw = box.w - (cx - box.x) - 8.0f;
        // 첫 줄: 이름과 레벨 (저장이 없으면 상태)
        if (slot.has_save()) {
            ui_line(painter, {cx, ty, cw, line_h}, slot.hero_name, theme.text, row_alpha, engine::TextAlign::Left,
                    engine::FontStyle::Bold);
            ui_line(painter, {cx, ty, cw, line_h}, std::format("Lv {}", slot.level), theme.text, row_alpha,
                    engine::TextAlign::Right);
        }
        // 둘째 줄: 지역·플레이 시간, 또는 상태 설명
        const float ty2 = ty + line_h;
        switch (slot.state) {
            case State::Empty:
                ui_line(painter, {cx, ty, cw, line_h}, "비어 있음", theme.text_dim, row_alpha);
                break;
            case State::Ready: {
                const std::string area = map_name_ ? map_name_(slot.map) : std::string();
                ui_line(painter, {cx, ty2, cw, line_h}, area.empty() ? slot.map : area, theme.text_dim, row_alpha);
                ui_line(painter, {cx, ty2, cw, line_h}, "플레이 " + play_time_text(slot.play_time_seconds),
                        theme.text_dim, row_alpha, engine::TextAlign::Right);
                break;
            }
            case State::Damaged:
                ui_line(painter, {cx, slot.has_save() ? ty2 : ty, cw, line_h}, "손상된 저장 · 고르면 백업을 찾아요",
                        kWarnColor, row_alpha);
                break;
            case State::TooNew:
                ui_line(painter, {cx, slot.has_save() ? ty2 : ty, cw, line_h}, "새 버전의 저장 · 열 수 없어요",
                        kWarnColor, row_alpha);
                break;
        }
        y += kRowHeight + kRowGap;
    }
    // 아래 키 안내 (창 바로 아래)
    ui_line(painter, {panel.x, panel.y + panel.h + 6.0f, panel.w, line_h}, "Enter 고르기 · Esc 뒤로", theme.text_dim,
            alpha, engine::TextAlign::Center);

    // "덮어쓸까요?" 작은 창 (새 게임)
    if (!picker.confirming_overwrite()) return;
    const auto& slot = picker.slots()[picker.cursor()];
    const engine::RectF box{std::round((screen.x - kConfirmWidth) * 0.5f),
                            std::round(panel.y + (panel.h - kConfirmHeight) * 0.5f), kConfirmWidth, kConfirmHeight};
    painter.panel(box);
    const float bx = box.x + kPadding;
    const float bw = box.w - kPadding * 2.0f;
    ui_line(painter, {bx, box.y + kPadding, bw, line_h}, std::format("슬롯 {}에 저장이 있어요", slot.slot), kTitleColor,
            1.0f, engine::TextAlign::Center, engine::FontStyle::Bold);
    ui_line(painter, {bx, box.y + kPadding + line_h * 1.2f, bw, line_h}, "새 게임으로 덮어쓸까요?", theme.text, 1.0f,
            engine::TextAlign::Center);
    ui_line(painter, {bx, box.y + kPadding + line_h * 2.6f, bw, line_h}, "Enter 덮어쓰기 · Esc 그만두기",
            theme.text_focused, 1.0f, engine::TextAlign::Center);
}

}  // namespace wind::client
