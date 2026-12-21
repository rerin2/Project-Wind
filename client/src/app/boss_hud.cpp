// 이 파일은 무엇을 하나요?
// 보스 화면 그리기 (설명은 boss_hud.hpp, 값은 VISUALS.md "Boss show").

#include "app/boss_hud.hpp"

#include "engine/ui/ui_painter.hpp"
#include "game/presentation/boss_show.hpp"

#include <algorithm>
#include <cmath>

namespace wind::client {
namespace {

// 검은 띠 (등장 장면)
constexpr float kLetterboxHeight = 36.0f;  // 다 들어왔을 때 위아래 띠 높이
constexpr engine::Color kLetterbox{0, 0, 0, 255};
// 이름 자막: 화면 높이의 70% 자리 (2배로 커진 보스 몸 아래)
constexpr float kTitleY = 0.70f;
constexpr float kTitleLine = 28.0f;  // 이름 양옆 짧은 선 길이
constexpr float kTitleGap = 10.0f;   // 선과 이름 사이
constexpr engine::Color kTitleColor{244, 240, 255, 255};    // 이름 (눈빛 흰색)
constexpr engine::Color kEpithetColor{196, 176, 236, 255};  // 별칭과 선 (안개 문과 같은 라벤더)
// 보스 바: 아래 단축 칸(위쪽 끝 328) 바로 위, 가운데
constexpr float kBarInnerWidth = 280.0f;
constexpr float kBarHeight = 8.0f;   // 테두리 포함
constexpr float kBarBottom = 42.0f;  // 화면 아래에서 바 아래쪽 끝까지 (단축 칸 위 10픽셀)
constexpr float kNameGap = 2.0f;     // 이름과 바 사이
constexpr engine::Color kBarOutline{16, 19, 28, 255};   // HUD 바와 같아요
constexpr engine::Color kBarEmpty{40, 44, 60, 255};
constexpr engine::Color kBarTrail{250, 238, 196, 255};  // 방금 줄어든 만큼 (크림색)
constexpr engine::Color kBarFill{200, 64, 88, 255};     // 보스 HP (진홍)
constexpr engine::Color kEnragedFill{222, 92, 214, 255};  // 성난 보스 (보랏빛 분홍)
constexpr engine::Color kEnrageNotch{240, 232, 200, 200}; // 성나는 HP 자리 눈금
constexpr engine::Color kNameColor{236, 228, 250, 255};
// 하얀 번쩍임 (이겼을 때)
constexpr float kFlashAlpha = 0.85f;  // 가장 밝을 때도 85% (화면이 완전히 하얘지지 않게)

// 위아래 검은 띠
void draw_letterbox(engine::Renderer& renderer, engine::Vec2 screen, float amount) {
    const float h = std::round(kLetterboxHeight * amount);
    if (h <= 0.0f) return;
    renderer.fill_rect({0.0f, 0.0f, screen.x, h}, kLetterbox);
    renderer.fill_rect({0.0f, screen.y - h, screen.x, h}, kLetterbox);
}

// 등장 자막: 작은 별칭, 그 아래 큰 이름과 양옆 선
void draw_title(engine::UiPainter& painter, engine::Vec2 screen, const game::BossHud& hud) {
    if (hud.title <= 0.0f) return;
    float y = std::round(screen.y * kTitleY);
    engine::TextStyle small{engine::FontStyle::Regular, kEpithetColor, engine::TextAlign::Center, 1, false};
    if (!hud.epithet.empty()) {
        const float h = painter.line_height(engine::FontStyle::Regular);
        painter.text({0.0f, y, screen.x, h}, hud.epithet, small, hud.title);
        y += h + 2.0f;
    }
    const auto font = engine::FontStyle::Title;
    const float h = painter.line_height(font);
    const float w = std::min(screen.x - 2.0f * (kTitleLine + kTitleGap), painter.measure(font, hud.name));
    engine::TextStyle big{font, kTitleColor, engine::TextAlign::Center, 1, false};
    painter.text({0.0f, y, screen.x, h}, hud.name, big, hud.title);
    // 양옆 선: 이름 가운데 높이에 1픽셀
    const float line_y = std::round(y + h * 0.5f);
    const float left = std::round((screen.x - w) * 0.5f - kTitleGap - kTitleLine);
    const float right = std::round((screen.x + w) * 0.5f + kTitleGap);
    const engine::Color line = engine::with_alpha(kEpithetColor, hud.title);
    painter.renderer().fill_rect({left, line_y, kTitleLine, 1.0f}, line);
    painter.renderer().fill_rect({right, line_y, kTitleLine, 1.0f}, line);
}

// 화면 아래 보스 HP 바: 이름, 테두리, 빈칸, 꼬리, 바, 성나는 자리 눈금
void draw_bar(engine::UiPainter& painter, engine::Vec2 screen, const game::BossHud& hud) {
    if (hud.bar_alpha <= 0.0f) return;
    const float a = hud.bar_alpha;
    const engine::RectF outer{std::round((screen.x - kBarInnerWidth - 2.0f) * 0.5f), screen.y - kBarBottom - kBarHeight,
                              kBarInnerWidth + 2.0f, kBarHeight};
    const engine::RectF inner{outer.x + 1.0f, outer.y + 1.0f, kBarInnerWidth, kBarHeight - 2.0f};
    // 이름: 바 왼쪽 위
    const float name_h = painter.line_height(engine::FontStyle::Bold);
    engine::TextStyle style{engine::FontStyle::Bold, kNameColor, engine::TextAlign::Left, 1, false};
    painter.text({outer.x, outer.y - kNameGap - name_h, outer.w, name_h}, hud.name, style, a);
    auto& renderer = painter.renderer();
    renderer.fill_rect(outer, engine::with_alpha(kBarOutline, a));
    renderer.fill_rect(inner, engine::with_alpha(kBarEmpty, a));
    // 꼬리 먼저, 그 위에 진짜 바 (반 픽셀이 생기지 않게 반올림)
    renderer.fill_rect({inner.x, inner.y, std::round(inner.w * hud.trail), inner.h}, engine::with_alpha(kBarTrail, a));
    const engine::Color fill = hud.enraged ? kEnragedFill : kBarFill;
    renderer.fill_rect({inner.x, inner.y, std::round(inner.w * hud.bar), inner.h}, engine::with_alpha(fill, a));
    if (hud.enrage_mark > 0.0f && !hud.enraged) {  // 아직 안 성났으면 "여기서 성나요" 눈금
        const float x = inner.x + std::round(inner.w * hud.enrage_mark);
        renderer.fill_rect({x, inner.y, 1.0f, inner.h}, engine::with_alpha(kEnrageNotch, a));
    }
}

}  // namespace

void draw_boss_hud(engine::UiPainter& painter, engine::Vec2 screen, const game::BossHud& hud) {
    draw_letterbox(painter.renderer(), screen, hud.letterbox);
    draw_title(painter, screen, hud);
    draw_bar(painter, screen, hud);
    if (hud.flash > 0.0f) {  // 이겼을 때 하얀 번쩍임 (번쩍임 설정을 이미 곱했어요)
        painter.renderer().fill_rect({0.0f, 0.0f, screen.x, screen.y},
                                     engine::with_alpha({255, 255, 255, 255}, hud.flash * kFlashAlpha));
    }
}

}  // namespace wind::client
