// 이 파일은 무엇을 하나요?
// 대화창 그리기. 자리·색 값의 이유는 docs/VISUALS.md "Dialogue window" 절에 있어요.

#include "app/dialogue_view.hpp"

#include "app/ui_text.hpp"
#include "engine/render/renderer.hpp"
#include "engine/text/text_layout.hpp"
#include "engine/text/utf8.hpp"
#include "engine/tween/easing.hpp"
#include "engine/ui/ui_painter.hpp"
#include "game/ui/dialogue_box.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string_view>
#include <utility>

namespace wind::client {
namespace {

constexpr float kAppearSeconds = 0.2f;     // 창이 올라오는 시간 (명세 6.9: 0.15~0.25초)
constexpr float kRise = 14.0f;             // 아래에서 올라오는 거리 (픽셀)
constexpr float kPanelWidth = 560.0f;
constexpr float kPanelHeight = 92.0f;
constexpr float kPanelBottom = 10.0f;      // 화면 아래와의 틈
constexpr float kPadding = 14.0f;
constexpr float kPortraitSize = 64.0f;
constexpr float kTextLeft = kPadding + kPortraitSize + 14.0f;
constexpr float kNameHeight = 17.0f;       // 이름 줄 높이 (말은 그 아래부터)
constexpr std::size_t kMaxLines = 3;
constexpr float kHintWidth = 96.0f;        // "[Esc] 건너뛰기" 자리
constexpr float kChoiceHeight = 20.0f;
constexpr float kChoiceGap = 3.0f;
constexpr float kChoicePadX = 16.0f;       // 선택지 글 양옆 여백
constexpr float kChoiceMinWidth = 150.0f;
constexpr float kChoiceStagger = 0.05f;    // 선택지가 하나씩 늦게 나타나는 간격
constexpr float kChoiceSeconds = 0.15f;    // 선택지 하나가 나타나는 시간
constexpr float kArrowHz = 1.2f;
constexpr engine::Color kNameColor{255, 226, 150, 255};      // 이름 (금빛)
constexpr engine::Color kPortraitBorder{232, 200, 120, 255};  // 얼굴 테두리 (창 모서리 금색과 같아요)
constexpr engine::Color kArrowColor{255, 233, 168, 255};

// 글에서 앞의 count글자만 (한글이 중간에 잘리지 않게)
std::string_view first_chars(std::string_view text, std::size_t count) {
    std::size_t bytes = 0;
    for (std::size_t i = 0; i < count && bytes < text.size(); ++i) bytes += engine::utf8_char_length(text, bytes);
    return text.substr(0, bytes);
}

}  // namespace

void DialogueView::show(std::string name, engine::TextureHandle portrait) {
    name_ = std::move(name);
    portrait_ = portrait;
    clock_ = 0.0f;
}

void DialogueView::update(float dt_seconds, const game::DialogueBox& box) {
    const float step = dt_seconds / kAppearSeconds;
    appear_ = std::clamp(appear_ + (box.is_open() ? step : -step), 0.0f, 1.0f);
    clock_ += dt_seconds;
}

void DialogueView::draw(engine::UiPainter& painter, engine::Vec2 screen, const game::DialogueBox& box) const {
    if (!visible()) return;
    const float eased = engine::ease(engine::Ease::OutCubic, appear_);
    const engine::RectF panel{std::round((screen.x - kPanelWidth) * 0.5f),
                              std::round(screen.y - kPanelBottom - kPanelHeight + kRise * (1.0f - eased)), kPanelWidth,
                              kPanelHeight};
    painter.panel(panel, eased);
    // 얼굴: 창과 함께 나타나요
    const engine::RectF face{panel.x + kPadding, panel.y + kPadding, kPortraitSize, kPortraitSize};
    engine::SpriteDraw sprite;
    sprite.texture = portrait_;
    sprite.dest = face;
    sprite.tint = engine::with_alpha({255, 255, 255, 255}, eased);
    painter.renderer().draw_sprite(sprite);
    ui_border(painter.renderer(), {face.x - 1.0f, face.y - 1.0f, face.w + 2.0f, face.h + 2.0f},
              engine::with_alpha(kPortraitBorder, eased));
    if (!box.is_open() || !settled()) return;  // 글은 창이 다 올라온 뒤에
    draw_words(painter, panel, box);
    if (box.choosing()) draw_choices(painter, panel, box);
}

void DialogueView::draw_words(engine::UiPainter& painter, engine::RectF panel, const game::DialogueBox& box) const {
    const float left = panel.x + kTextLeft;
    const float width = panel.w - kTextLeft - kPadding;
    const float top = panel.y + kPadding - 3.0f;
    const auto font = engine::FontStyle::Regular;
    const float line_height = painter.line_height(font);
    ui_line(painter, {left, top, width - kHintWidth, line_height}, name_, kNameColor, 1.0f, engine::TextAlign::Left,
            engine::FontStyle::Bold);
    ui_line(painter, {left + width - kHintWidth, top, kHintWidth, line_height}, "[Esc] 건너뛰기",
            painter.theme().text_dim, 0.8f, engine::TextAlign::Right);

    // 줄바꿈은 "다 나온 글"로 먼저 정해요. 나오는 글자만큼만 보여 줘서, 글자가 줄을 옮겨 다니지 않아요.
    engine::TextLayoutOptions options;
    options.max_width = width;
    options.line_height = line_height;
    const auto layout = engine::layout_text(
        box.node().text, [&](std::string_view part) { return painter.measure(font, part); }, options);
    std::size_t left_chars = box.shown_chars();
    for (std::size_t i = 0; i < layout.lines.size() && left_chars > 0; ++i) {
        const std::string& whole = layout.lines[i].text;
        const std::size_t count = std::min(left_chars, engine::utf8_count(whole));
        engine::RectF line{left, top + kNameHeight + layout.lines[i].y, width, line_height};
        if (i + 1 == kMaxLines && layout.lines.size() > kMaxLines) line.w = 0.0f;  // 네 줄째가 있으면 잘림 경고가 나게
        ui_line(painter, line, first_chars(whole, count), painter.theme().text);
        if (i + 1 == kMaxLines) break;
        left_chars -= count;
        if (left_chars > 0) --left_chars;  // 줄을 바꾸며 빠진 띄어쓰기 한 칸
    }
    // 다음으로 넘길 수 있으면 오른쪽 아래 화살표가 까딱까딱 (선택지가 있으면 버튼이 대신해요)
    if (!box.fully_shown() || box.choosing()) return;
    const float bob = std::round(1.5f + 1.5f * std::sin(clock_ * kArrowHz * 2.0f * std::numbers::pi_v<float>));
    const float x = panel.x + panel.w - kPadding - 8.0f;
    const float y = panel.y + panel.h - kPadding - 6.0f + bob;
    for (int row = 0; row < 4; ++row) {  // 아래를 가리키는 세모: 7·5·3·1픽셀 줄
        const auto inset = static_cast<float>(row);
        painter.renderer().fill_rect({x + inset, y + inset, 7.0f - inset * 2.0f, 1.0f}, kArrowColor);
    }
}

void DialogueView::draw_choices(engine::UiPainter& painter, engine::RectF panel, const game::DialogueBox& box) const {
    const auto& choices = box.node().choices;
    float width = kChoiceMinWidth;  // 가장 긴 글에 맞춰 모두 같은 너비로
    for (const auto& choice : choices) {
        width = std::max(width, painter.measure(engine::FontStyle::Regular, choice.text) + kChoicePadX * 2.0f);
    }
    width = std::round(width);
    const auto count = static_cast<float>(choices.size());
    const float top = panel.y - 6.0f - count * kChoiceHeight - (count - 1.0f) * kChoiceGap;
    for (std::size_t i = 0; i < choices.size(); ++i) {
        const float delay = static_cast<float>(i) * kChoiceStagger;  // 위에서부터 차례로
        const float t = std::clamp((box.choice_seconds() - delay) / kChoiceSeconds, 0.0f, 1.0f);
        if (t <= 0.0f) continue;
        const float eased = engine::ease(engine::Ease::OutCubic, t);
        const engine::RectF rect{panel.x + panel.w - width,
                                 std::round(top + static_cast<float>(i) * (kChoiceHeight + kChoiceGap) + 6.0f * (1.0f - eased)),
                                 width, kChoiceHeight};
        painter.button(rect, choices[i].text, i == box.focus(), eased);
    }
}

}  // namespace wind::client
