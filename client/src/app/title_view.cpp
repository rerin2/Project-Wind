// 이 파일은 무엇을 하나요?
// 타이틀 로고·첫 메뉴 그리기예요 (title_view.hpp 설명 참고). 연출 값은 docs/VISUALS.md "타이틀 화면"과 같아요.

#include "app/title_view.hpp"

#include "app/ui_text.hpp"
#include "engine/render/renderer.hpp"
#include "engine/tween/easing.hpp"
#include "engine/ui/ui_painter.hpp"
#include "game/ui/title_screen.hpp"

#include "wind/version.hpp"

#include <algorithm>
#include <cmath>
#include <string>

namespace wind::client {
namespace {

constexpr engine::Color kLogoColor{255, 226, 150, 255};    // 로고 (따뜻한 금빛)
constexpr engine::Color kLogoDeep{20, 16, 34, 255};        // 로고 뒤 깊은 그림자
constexpr engine::Color kLineColor{230, 190, 110, 255};    // 로고 아래 줄
constexpr engine::Color kGlintColor{255, 250, 225, 255};   // 줄 위를 지나가는 반짝임
constexpr engine::Color kShade{8, 10, 20, 255};            // 배경 덮개 색 (알파는 줄마다)
constexpr float kLogoY = 62.0f;           // 로고 윗줄 (다 내려온 자리)
constexpr float kLogoDrop = 18.0f;        // 위에서 이만큼 내려와요
constexpr float kLogoFadePart = 0.6f;     // 로고 시간의 앞 60% 동안 진해져요
constexpr float kLineWidth = 220.0f;      // 금빛 줄 길이 (다 뻗었을 때)
constexpr float kLineStart = 0.4f;        // 로고 시간의 40%부터 뻗기 시작
constexpr float kLineGap = 8.0f;          // 로고 글자 아래에서 줄까지
constexpr float kGlintSpeed = 70.0f;      // 반짝임이 지나가는 빠르기 (픽셀/초)
constexpr float kGlintLength = 26.0f;     // 반짝임 길이
constexpr float kGlintPause = 120.0f;     // 한 번 지나간 뒤 쉬는 거리 (픽셀, 시간으로 약 1.7초)
constexpr float kMenuY = 188.0f;          // 첫 버튼 윗줄
constexpr float kButtonWidth = 132.0f;
constexpr float kButtonHeight = 20.0f;
constexpr float kButtonGap = 6.0f;
constexpr float kMenuRise = 12.0f;        // 메뉴가 아래에서 올라오는 거리
constexpr float kDisabledAlpha = 0.4f;    // 고를 수 없는 버튼 진하기
constexpr float kShadeTop = 110.0f;       // 위 덮개 높이
constexpr float kShadeBottom = 120.0f;    // 아래 덮개 높이
constexpr float kShadeTopAlpha = 0.55f;   // 맨 위 진하기
constexpr float kShadeBottomAlpha = 0.65f;
constexpr int kShadeStrips = 12;          // 덮개를 몇 줄로 나눠 그라데이션을 만들지
constexpr float kFooterMargin = 8.0f;     // 화면 아래·오른쪽에서 글까지

// 진하기를 0~255 알파로
std::uint8_t to_alpha(float alpha) {
    return static_cast<std::uint8_t>(std::clamp(alpha, 0.0f, 1.0f) * 255.0f);
}

// 위(또는 아래)로 갈수록 진해지는 띠. top이 true면 위쪽 띠
void shade_band(engine::Renderer& renderer, float y, float height, float width, float max_alpha, bool top) {
    const float strip = height / static_cast<float>(kShadeStrips);
    for (int i = 0; i < kShadeStrips; ++i) {
        const float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(kShadeStrips);  // 띠 안의 위치 0~1
        const float edge = top ? 1.0f - t : t;  // 화면 가장자리 쪽이 1
        engine::Color color = kShade;
        color.a = to_alpha(max_alpha * edge * edge);  // 제곱으로 부드럽게 사라져요
        renderer.fill_rect({0.0f, y + strip * static_cast<float>(i), width, std::ceil(strip)}, color);
    }
}

}  // namespace

void draw_title_shade(engine::UiPainter& painter, engine::Vec2 screen) {
    engine::Renderer& renderer = painter.renderer();
    shade_band(renderer, 0.0f, kShadeTop, screen.x, kShadeTopAlpha, true);
    shade_band(renderer, screen.y - kShadeBottom, kShadeBottom, screen.x, kShadeBottomAlpha, false);
}

void draw_title_logo(engine::UiPainter& painter, engine::Vec2 screen, const game::TitleScreen& title, float alpha) {
    const float p = title.logo_progress();
    // 1) 글자: 앞부분에서 진해지고, 위에서 내려와 살짝 지나쳤다 돌아와요 (OutBack)
    const float fade = engine::ease(engine::Ease::OutQuad, p / kLogoFadePart) * alpha;
    const float y = std::round(kLogoY - kLogoDrop * (1.0f - engine::ease(engine::Ease::OutBack, p)));
    const engine::FontStyle font = engine::FontStyle::Title;
    const float line_h = painter.line_height(font);
    const std::string_view name = kGameName;
    // 깊은 그림자를 2픽셀 아래·오른쪽에 먼저, 그 위에 금빛 글자 (1픽셀 그림자는 painter가 넣어요)
    engine::TextStyle deep{font, kLogoDeep, engine::TextAlign::Center, 1, false, false};
    painter.text({2.0f, y + 2.0f, screen.x, line_h}, name, deep, fade * 0.7f);
    engine::TextStyle gold{font, kLogoColor, engine::TextAlign::Center, 1, false, true};
    painter.text({0.0f, y, screen.x, line_h}, name, gold, fade);

    // 2) 금빛 줄: 가운데서 양쪽으로 뻗어요
    const float grow = engine::ease(engine::Ease::OutCubic, (p - kLineStart) / (1.0f - kLineStart));
    const float width = std::round(kLineWidth * grow);
    if (width < 1.0f) return;
    engine::Renderer& renderer = painter.renderer();
    const float line_y = y + line_h + kLineGap;
    const float left = std::round((screen.x - width) * 0.5f);
    engine::Color line = kLineColor;
    line.a = to_alpha(fade);
    renderer.fill_rect({left, line_y, width, 1.0f}, line);
    // 3) 반짝임: 다 나타난 뒤 줄 위를 왼쪽에서 오른쪽으로 지나가요 (지나간 뒤 잠깐 쉬어요)
    if (p < 1.0f) return;
    const float travel = kLineWidth + kGlintLength + kGlintPause;
    const float head = std::fmod(title.seconds() * kGlintSpeed, travel) - kGlintLength;  // 반짝임 왼쪽 끝
    const float from = std::max(head, 0.0f);
    const float to = std::min(head + kGlintLength, width);
    if (to <= from) return;
    engine::Color glint = kGlintColor;
    glint.a = to_alpha(alpha);
    renderer.fill_rect({left + std::round(from), line_y, std::round(to - from), 1.0f}, glint);
}

void draw_title_menu(engine::UiPainter& painter, engine::Vec2 screen, const game::TitleScreen& title) {
    const float p = engine::ease(engine::Ease::OutCubic, title.menu_progress());
    if (p <= 0.0f) return;
    const auto& menu = title.menu();
    float y = std::round(kMenuY + kMenuRise * (1.0f - p));
    for (std::size_t i = 0; i < game::TitleMenu::kItemCount; ++i) {
        const auto item = static_cast<game::TitleMenu::Item>(i);
        const bool enabled = menu.enabled(item);
        const engine::RectF button{std::round((screen.x - kButtonWidth) * 0.5f), y, kButtonWidth, kButtonHeight};
        painter.button(button, game::TitleMenu::label(item), enabled && item == menu.current(),
                       p * (enabled ? 1.0f : kDisabledAlpha));
        y += kButtonHeight + kButtonGap;
    }
    // 아래 키 안내와 버전
    const auto& theme = painter.theme();
    const float line_h = painter.line_height(engine::FontStyle::Regular);
    const float footer_y = screen.y - kFooterMargin - line_h;
    ui_line(painter, {0.0f, footer_y, screen.x, line_h}, "방향키 고르기 · Enter 정하기", theme.text_dim, p,
            engine::TextAlign::Center);
    ui_line(painter, {0.0f, footer_y, screen.x - kFooterMargin, line_h}, "v" + std::string(kVersion), theme.text_dim,
            p, engine::TextAlign::Right);
}

}  // namespace wind::client
