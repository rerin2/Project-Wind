#pragma once

// 이 파일은 무엇을 하나요?
// 타이틀의 슬롯 고르기 화면을 그려요. (명세 13.1, 17a)
// - 가운데 창 하나에 슬롯 세 줄: 이름·레벨·지역·플레이 시간, 또는 "비어 있음"·"손상된 저장"·"새 버전의 저장".
// - 고른 줄은 금빛 버튼 테두리, 고를 수 없는 줄은 흐리게.
// - 고를 수 없는 줄에서 Enter를 누르면 창이 좌우로 살짝 흔들려요.
// - 새 게임으로 저장이 있는 슬롯을 고르면 "덮어쓸까요?" 작은 창이 위에 떠요.
// 창은 열릴 때 살짝 커지며(OutBack) 나타나요.

#include "engine/core/math.hpp"

#include <functional>
#include <string>
#include <string_view>

namespace wind::engine {
class UiPainter;
}

namespace wind::game {
class SlotPicker;
}

namespace wind::client {

class SlotListView {
public:
    // 맵 파일 → 보여 줄 지역 이름 (모르면 빈 글자)
    using MapName = std::function<std::string(std::string_view map)>;

    explicit SlotListView(MapName map_name) : map_name_(std::move(map_name)) {}

    // 화면 한 장마다: 거절 흔들림 시계 (거절 횟수가 늘면 흔들기 시작)
    void update(float dt_seconds, const game::SlotPicker& picker);
    // page_seconds: 이 화면에 온 뒤 흐른 시간 (나타나기 트윈)
    void draw(engine::UiPainter& painter, engine::Vec2 screen, const game::SlotPicker& picker,
              float page_seconds) const;

private:
    MapName map_name_;
    unsigned seen_denied_ = 0;   // 마지막으로 본 거절 횟수
    float shake_left_ = 0.0f;    // 남은 흔들림 시간 (초)
};

}  // namespace wind::client
