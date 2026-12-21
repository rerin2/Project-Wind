// 이 파일은 무엇을 하나요?
// 월드 그리기 순서. 순서가 바뀌면 밤에 안 보이거나 HUD까지 흑백이 되니 조심해요.

#include "app/world_drawing.hpp"

#include "app/damage_number_drawing.hpp"
#include "engine/render/render_queue.hpp"
#include "engine/render/renderer.hpp"
#include "engine/ui/ui_painter.hpp"
#include "game/states/field_state.hpp"

namespace wind::client {

void draw_world(engine::Renderer& renderer, engine::UiPainter& painter, engine::RenderQueue& queue, game::FieldState& field) {
    // 그릴 것을 목록에 모으고, 순서대로 줄 세운 다음, 한 번에 그려요
    queue.clear();
    field.render(queue);
    queue.sort();
    // 월드(땅 ~ 공중 효과) → 조명 → 조명을 안 받는 것(스스로 빛나는 것, 전경, 충돌 표시)
    renderer.submit(queue, engine::DrawLayer::Ground, engine::DrawLayer::WorldFx);
    renderer.apply_lighting(field.lighting());
    renderer.submit(queue, engine::DrawLayer::Glow, engine::DrawLayer::DebugOverlay);
    // 피해 숫자: 조명 뒤라 밤에도 잘 보이고, HUD보다 아래예요 (10b)
    draw_damage_numbers(painter, field.camera(), field.damage_numbers());
    // 보스 등장 장면 줌 (19c): 다 그린 월드를 보스 몸 가운데로 키워요. HUD는 이 뒤라 그대로예요.
    renderer.apply_zoom(field.zoom_focus(), field.zoom());
    // 쓰러졌으면 지금까지 그린 월드를 흑백으로 (12b). HUD와 "쓰러졌다" 글자는 이 뒤라 색이 남아요.
    renderer.apply_desaturation(field.desaturation());
}

}  // namespace wind::client
