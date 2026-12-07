#pragma once

// 이 파일은 무엇을 하나요?
// 새 게임 이름 입력 화면을 그려요. (명세 8.1, 13.1, 17a)
// - 가운데 창: 제목, 글자 칸(지은 이름 + 조합 중인 글자에 밑줄 + 깜빡이는 커서), 글자 수 "3/12", 키 안내.
// - 비어 있으면 칸에 흐린 "나비"가 보여요 (그대로 Enter면 이 이름).
// - 12글자가 차서 글자를 버리면 칸이 좌우로 살짝 흔들려요.

#include "engine/core/math.hpp"

#include <string_view>

namespace wind::engine {
class UiPainter;
}

namespace wind::game {
class NameEntry;
}

namespace wind::client {

class NameEntryView {
public:
    // 화면 한 장마다: 커서 깜빡임, 넘침 흔들림 시계
    void update(float dt_seconds, const game::NameEntry& entry);
    // composition: 입력기가 조합 중인 글자, page_seconds: 이 화면에 온 뒤 흐른 시간 (나타나기 트윈)
    void draw(engine::UiPainter& painter, engine::Vec2 screen, const game::NameEntry& entry,
              std::string_view composition, float page_seconds) const;

private:
    float seconds_ = 0.0f;       // 커서 깜빡임 시계
    unsigned seen_refused_ = 0;  // 마지막으로 본 넘침 횟수
    float shake_left_ = 0.0f;    // 남은 흔들림 시간 (초)
};

}  // namespace wind::client
