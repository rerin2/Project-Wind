// 이 파일은 무엇을 하나요?
// 이름 입력 화면 그리기예요 (name_entry_view.hpp 설명 참고).

#include "app/name_entry_view.hpp"

#include "app/ui_text.hpp"
#include "engine/render/renderer.hpp"
#include "engine/tween/easing.hpp"
#include "engine/ui/ui_painter.hpp"
#include "game/ui/name_entry.hpp"

#include "wind/progression/hero_name.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <string>

namespace wind::client {
namespace {

constexpr float kPanelWidth = 300.0f;
constexpr float kPanelY = 124.0f;
constexpr float kPadding = 14.0f;
constexpr float kFieldHeight = 24.0f;       // 글자 칸 높이
constexpr float kFieldPadding = 8.0f;       // 글자 칸 안쪽 왼쪽 여백
constexpr float kAppearSeconds = 0.22f;     // 창이 나타나는 시간
constexpr float kAppearScale = 0.06f;       // 나타날 때 작은 데서 커지는 정도
constexpr float kCaretPeriod = 1.0f;        // 커서 깜빡임 한 번 (초, 반은 보이고 반은 숨어요)
constexpr float kShakeSeconds = 0.3f;
constexpr float kShakePixels = 3.0f;
constexpr float kShakeWaves = 3.0f;
constexpr engine::Color kTitleColor{255, 233, 168, 255};  // 제목 (옅은 금빛)
constexpr engine::Color kCaretColor{255, 233, 168, 255};  // 커서
constexpr engine::Color kComposeColor{170, 200, 255, 255};  // 조합 중인 글자와 밑줄 (옅은 하늘색)

}  // namespace

void NameEntryView::update(float dt_seconds, const game::NameEntry& entry) {
    const float dt = std::max(dt_seconds, 0.0f);
    seconds_ += dt;
    if (entry.refused_count() != seen_refused_) {
        seen_refused_ = entry.refused_count();
        shake_left_ = kShakeSeconds;
    }
    shake_left_ = std::max(shake_left_ - dt, 0.0f);
}

void NameEntryView::draw(engine::UiPainter& painter, engine::Vec2 screen, const game::NameEntry& entry,
                         std::string_view composition, float page_seconds) const {
    const auto& theme = painter.theme();
    const float line_h = painter.line_height(engine::FontStyle::Regular);
    const float appear = std::clamp(page_seconds / kAppearSeconds, 0.0f, 1.0f);
    const float alpha = engine::ease(engine::Ease::OutQuad, appear);
    const float scale = 1.0f - kAppearScale * (1.0f - engine::ease(engine::Ease::OutBack, appear));
    const float height = kPadding * 2.0f + line_h * 1.6f + kFieldHeight + line_h * 1.8f;
    const float w = std::round(kPanelWidth * scale);
    const float h = std::round(height * scale);
    const engine::RectF panel{std::round((screen.x - w) * 0.5f), std::round(kPanelY + (height - h) * 0.5f), w, h};
    painter.panel(panel, alpha);
    if (appear < 1.0f) return;

    const float x = panel.x + kPadding;
    const float inner_w = panel.w - kPadding * 2.0f;
    float y = panel.y + kPadding;
    ui_line(painter, {x, y, inner_w, line_h}, "이름을 지어 주세요", kTitleColor, alpha, engine::TextAlign::Left,
            engine::FontStyle::Bold);
    // 글자 수 (오른쪽 위)
    ui_line(painter, {x, y, inner_w, line_h},
            std::format("{}/{}", entry.length(), progression::kMaxHeroNameChars), theme.text_dim, alpha,
            engine::TextAlign::Right);
    y += line_h * 1.6f;

    // 글자 칸: 버튼 테두리(금빛) 안에 이름 + 조합 중인 글자 + 커서. 넘치면 좌우로 흔들려요
    const float shake_t = shake_left_ / kShakeSeconds;
    const float shake = kShakePixels * shake_t * std::sin((1.0f - shake_t) * kShakeWaves * 2.0f * 3.14159265f);
    const engine::RectF field{std::round(x + shake), y, inner_w, kFieldHeight};
    painter.button(field, "", true, alpha);
    const float tx = field.x + kFieldPadding;
    const float ty = field.y + std::round((kFieldHeight - line_h) * 0.5f);
    const float text_w = field.w - kFieldPadding * 2.0f;
    const std::string& name = entry.text();
    if (name.empty() && composition.empty()) {
        // 비어 있으면 기본 이름을 흐리게 (그대로 Enter면 이 이름)
        ui_line(painter, {tx, ty, text_w, line_h}, progression::kDefaultHeroName, theme.text_dim, alpha * 0.6f);
    } else {
        ui_line(painter, {tx, ty, text_w, line_h}, name, theme.text, alpha);
    }
    float caret_x = tx + painter.measure(engine::FontStyle::Regular, name);
    if (!composition.empty()) {
        // 조합 중인 글자: 이름 뒤에 하늘색으로, 아래에 밑줄 (아직 확정되지 않았다는 표시)
        const float cw = painter.measure(engine::FontStyle::Regular, composition);
        ui_line(painter, {caret_x, ty, std::max(text_w - (caret_x - tx), 0.0f), line_h}, composition, kComposeColor,
                alpha);
        engine::Color underline = kComposeColor;
        underline.a = static_cast<std::uint8_t>(alpha * 255.0f);
        painter.renderer().fill_rect({std::round(caret_x), ty + line_h, std::round(cw), 1.0f}, underline);
        caret_x += cw;
    }
    // 깜빡이는 커서 (1픽셀 세로줄)
    if (std::fmod(seconds_, kCaretPeriod) < kCaretPeriod * 0.5f) {
        engine::Color caret = kCaretColor;
        caret.a = static_cast<std::uint8_t>(alpha * 255.0f);
        painter.renderer().fill_rect({std::round(std::min(caret_x, tx + text_w)) + 1.0f, ty, 1.0f, line_h}, caret);
    }
    y += kFieldHeight + line_h * 0.6f;
    ui_line(painter, {x, y, inner_w, line_h}, "Enter 정하기 · Esc 뒤로", theme.text_dim, alpha,
            engine::TextAlign::Center);
    ui_line(painter, {x, y + line_h, inner_w, line_h}, "한글·영문, 1~12글자", theme.text_dim, alpha,
            engine::TextAlign::Center);
}

}  // namespace wind::client
