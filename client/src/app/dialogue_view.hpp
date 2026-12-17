#pragma once

// 이 파일은 무엇을 하나요?
// 대화창을 그려요. (명세 6.9, 11.1, 18a) 생각(글자 수, 고른 선택지)은 game::DialogueBox가 하고, 여기는 보여 주기만 해요.
// - 화면 아래에서 창이 사뿐히 올라와요. 왼쪽에 얼굴, 오른쪽 위에 이름, 그 아래 말이 세 줄까지.
// - 말이 다 나오면 오른쪽 아래에서 작은 화살표가 까딱거리고, 선택지가 있으면 창 위에 버튼이 하나씩 올라와요.
// - 대화가 끝나면 빈 창이 잠깐 내려가며 사라져요.

#include "engine/core/math.hpp"
#include "engine/render/render_types.hpp"

#include <string>

namespace wind::engine {
class UiPainter;
}
namespace wind::game {
class DialogueBox;
}

namespace wind::client {

class DialogueView {
public:
    // 새 대화: 말하는 사람의 이름과 얼굴 그림 (없으면 체크무늬 대신 그림)
    void show(std::string name, engine::TextureHandle portrait);
    // 화면 한 장마다: 창이 올라오고 내려가기, 화살표 시계
    void update(float dt_seconds, const game::DialogueBox& box);
    void draw(engine::UiPainter& painter, engine::Vec2 screen, const game::DialogueBox& box) const;

    // 창이 조금이라도 보이나요? (이동안 HUD를 숨겨요)
    [[nodiscard]] bool visible() const { return appear_ > 0.0f; }
    // 창이 다 올라왔나요? (그때부터 글자가 나와요)
    [[nodiscard]] bool settled() const { return appear_ >= 1.0f; }

private:
    void draw_words(engine::UiPainter& painter, engine::RectF panel, const game::DialogueBox& box) const;
    void draw_choices(engine::UiPainter& painter, engine::RectF panel, const game::DialogueBox& box) const;

    std::string name_;
    engine::TextureHandle portrait_;
    float appear_ = 0.0f;  // 0 = 숨음, 1 = 다 올라옴
    float clock_ = 0.0f;   // 화살표 까딱임
};

}  // namespace wind::client
