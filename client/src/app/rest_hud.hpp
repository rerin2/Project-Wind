#pragma once

// 이 파일은 무엇을 하나요?
// E 키 안내와 쿠션 알림 글자를 보여 줘요. (명세 8.7, 11.1, 13b, 18a)
// - "[E] 쉬기" / "[E] 말 걸기": 쿠션이나 마을 사람 가까이면 화면 아래 가운데에 살짝 떠올라요.
// - "주변이 너무 소란스럽다": 몬스터가 노리거나 방금 맞아서 못 쉬면 1.8초 동안 보여요.
// 게임 규칙은 바꾸지 않고, 필드가 알려 준 값만 보여 줘요.

#include "engine/core/math.hpp"

#include <optional>
#include <string>
#include <string_view>

namespace wind::engine {
class UiPainter;
}

namespace wind::client {

class RestHud {
public:
    // 화면 한 장마다: prompt = 보여 줄 안내 글 (비면 숨겨요), denied = 못 쉰 횟수 (늘면 알림)
    void update(float dt_seconds, std::string_view prompt, unsigned denied);
    void draw(engine::UiPainter& painter, engine::Vec2 screen) const;

    // 안내 투명도 0~1 (테스트·그리기용)
    [[nodiscard]] float prompt_alpha() const { return prompt_alpha_; }
    // 알림이 보이는 중인가요?
    [[nodiscard]] bool notice_visible() const { return notice_seconds_ > 0.0f; }

private:
    std::string prompt_text_;                 // 마지막 안내 글 (사라지는 동안에도 보여 줘야 해서 기억해요)
    float prompt_alpha_ = 0.0f;               // 안내 투명도 (서서히 바뀌어요)
    float notice_seconds_ = 0.0f;             // 알림이 보일 남은 시간
    std::optional<unsigned> denied_seen_;     // 마지막으로 본 "못 쉼" 횟수 (처음엔 없음)
};

}  // namespace wind::client
