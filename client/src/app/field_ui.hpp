#pragma once

// 이 파일은 무엇을 하나요?
// 필드 화면 위에 얹는 UI를 모아요. (명세 13.2)
// - HUD 바 세 줄, 위에서부터 HP·MP·스태미나 (모두 지연 바, 길이는 최대값에 비례, 12a)
//   - HP 바: 맞으면 빨간 바가 바로 줄고 크림색 꼬리가 잠깐 남아요. 늘 보여요.
//   - MP 바: 마술이 MP가 모자라 안 나가면 테두리가 빨갛게 깜빡여요. 늘 보여요.
//   - 스태미나 바: 가득 차면 흐려지고, 지치면 빨갛게 깜빡여요.
// - 지역 이름 배너 (새 맵에 들어가면 위에서 내려와 잠깐 보였다가 사라짐)
// - 오른쪽 아래 룬 숫자 (13c): 늘면 "+N"이 뜨고 굴러 올라가요, 쓰러져 잃으면 빨갛게 내려가요
// - "쓰러졌다" 화면 (12b): 주인공이 쓰러지면 주인공 아래쪽 띠와 글자, 그다음 "Enter: 바로 부활" 안내 (12c)
// - 캣닢 쿠션 "[E] 쉬기" 안내와 "주변이 너무 소란스럽다" 알림 (13b)
// - UI 시험판 (F7)
// 게임 규칙은 바꾸지 않고, 필드가 알려 준 값(스태미나 등)을 보여 주기만 해요.

#include "app/rest_hud.hpp"
#include "app/ui_test_panel.hpp"
#include "engine/ui/ui_painter.hpp"
#include "game/ui/area_banner.hpp"
#include "game/ui/delayed_bar.hpp"
#include "game/ui/fallen_screen.hpp"
#include "game/ui/rune_counter.hpp"

#include <cstdint>
#include <optional>
#include <string_view>

namespace wind::client {

// HUD가 보여 줄 필드 상태
struct HudInfo {
    float hp = 1.0f;          // 0~1 (12a)
    float hp_max = 100.0f;    // 최대 HP (바 길이가 이 값에 비례해요)
    float stamina = 1.0f;  // 0~1
    float stamina_max = 100.0f;  // 최대 스태미나 (바 길이용)
    bool exhausted = false;
    float mana = 1.0f;       // 0~1
    float mana_max = 50.0f;  // 최대 MP (바 길이가 이 값에 비례해요, 명세 13.2)
    unsigned mana_denied = 0;  // MP가 모자라 마술이 안 나간 횟수. 늘면 MP 바가 깜빡여요 (명세 9.2)
    bool fallen = false;       // 주인공이 쓰러져 있나 (12b: "쓰러졌다" 화면)
    std::string_view prompt;   // E 키 안내 글: "[E] 쉬기"(13b), "[E] 말 걸기"(18a). 비면 안내 없음
    unsigned rest_denied = 0;  // 소란스러워 못 쉰 횟수. 늘면 "주변이 너무 소란스럽다" (13b)
    std::int64_t runes = 0;       // 가진 룬 (오른쪽 아래 숫자, 13c)
    std::int64_t lost_runes = 0;  // 마지막으로 쓰러질 때 잃은 룬 ("쓰러졌다" 화면, 13c)
    std::int64_t vanished_runes = 0;  // 마지막으로 쓰러질 때 사라진 이전 흔적의 룬 ("쓰러졌다" 화면, 14e)
};

class FieldUi {
public:
    FieldUi();

    // 새 지역에 들어왔어요: 이름 배너를 보여 줘요.
    void enter_area(std::string_view display_name);
    // 배너에 다른 글을 띄워요 (13b: "캣닢 쿠션을 찾았다 — 이름")
    void announce(std::string_view text) { banner_.show(text); }
    [[nodiscard]] bool banner_visible() const { return banner_.visible(); }  // 다음 배너는 이게 사라진 뒤에 (18c)

    // 키 확인. UI가 키를 쓰고 있으면(시험판이 열림) 게임 입력을 막아야 해요.
    UiCommand handle_input(const engine::InputState& input, const game::InputBindings& bindings,
                           bool& consumed_quit);
    [[nodiscard]] bool captures_input() const { return panel_.open(); }
    // "쓰러졌다" 화면이 다 나타나서 부활해도 되나요? (12c)
    [[nodiscard]] bool fallen_ready() const { return fallen_.ready(); }

    void update(float dt_seconds, const HudInfo& hud);
    // HUD와 배너 (화면 전환 가림막보다 아래)
    void draw_hud(engine::UiPainter& painter, engine::Vec2 screen);
    // 시험판 (맨 위)
    void draw_panels(engine::UiPainter& painter, engine::Vec2 screen);

private:
    void draw_health(engine::UiPainter& painter);
    void draw_stamina(engine::UiPainter& painter);
    void draw_mana(engine::UiPainter& painter);
    void draw_banner(engine::UiPainter& painter, engine::Vec2 screen);
    void draw_fallen(engine::UiPainter& painter, engine::Vec2 screen);
    void draw_runes(engine::UiPainter& painter, engine::Vec2 screen);  // 오른쪽 아래 룬 (13c)

    game::AreaBanner banner_;
    game::FallenScreen fallen_;  // "쓰러졌다" 화면 시간표 (12b)
    RestHud rest_hud_;           // "[E] 쉬기" 안내와 "주변이 너무 소란스럽다" 알림 (13b)
    game::RuneCounter runes_;    // 룬 숫자 굴리기와 "+N" (13c)
    std::int64_t lost_runes_ = 0;  // "쓰러졌다" 화면에 보여 줄 잃은 룬 (13c)
    std::int64_t vanished_runes_ = 0;  // "쓰러졌다" 화면에 보여 줄 사라진 흔적의 룬 (14e)
    game::DelayedBar health_;
    game::DelayedBar stamina_;
    game::DelayedBar mana_;
    float hp_max_ = 100.0f;      // 바 길이 계산용
    float stamina_max_ = 100.0f;  // 바 길이 계산용
    float mana_max_ = 50.0f;  // 바 길이 계산용
    std::optional<unsigned> mana_denied_seen_;  // 마지막으로 본 "MP 모자람" 횟수 (처음엔 없음)
    float mana_blink_ = 0.0f;  // MP 바가 깜빡일 남은 시간 (초)
    bool exhausted_ = false;
    float clock_ = 0.0f;  // 깜빡임용 시계
    UiTestPanel panel_;
};

}  // namespace wind::client
