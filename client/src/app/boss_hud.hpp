#pragma once

// 이 파일은 무엇을 하나요?
// 보스 화면을 그려요 (19c): 등장 장면의 위아래 검은 띠와 이름 자막, 화면 아래 보스 HP 바, 이겼을 때 하얀 번쩍임.
// 무엇을 얼마나 보여 줄지는 game::BossShow가 정하고(BossHud), 여기서는 그리기만 해요.

namespace wind::engine {
class UiPainter;
struct Vec2;
}  // namespace wind::engine

namespace wind::game {
struct BossHud;
}

namespace wind::client {

// 월드와 HUD를 그린 다음, 화면 가리기(페이드)보다 먼저 불러요
void draw_boss_hud(engine::UiPainter& painter, engine::Vec2 screen, const game::BossHud& hud);

}  // namespace wind::client
