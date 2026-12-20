#pragma once

// 이 파일은 무엇을 하나요?
// 필드의 "월드"를 화면에 그리는 도우미 함수예요. (18d에서 FieldPlay에서 떼어 냈어요)
// 땅·캐릭터·효과 → 조명 → 빛나는 것 → 피해 숫자 → 쓰러졌을 때 흑백. HUD와 메뉴는 이 뒤에 따로 그려요.

namespace wind::engine {
class Renderer;
class RenderQueue;
class UiPainter;
}  // namespace wind::engine
namespace wind::game {
class FieldState;
}

namespace wind::client {

// queue: 그릴 것을 모으는 목록 (화면마다 다시 써서 새로 만드는 일을 줄여요)
void draw_world(engine::Renderer& renderer, engine::UiPainter& painter, engine::RenderQueue& queue, game::FieldState& field);

}  // namespace wind::client
