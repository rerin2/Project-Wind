#pragma once

// 이 파일은 무엇을 하나요?
// 타이틀 화면을 돌리는 곳이에요. (명세 13.1, 17a)
// - 켤 때 슬롯 세 개를 읽어 요약하고(SlotSummary), 초원 맵 배경(TitleBackdrop)을 만들어요.
// - 화면 한 장마다: 키 → game::TitleScreen(흐름) → 배경 움직이기 → 그리기.
// - 이름 입력 화면에서만 운영체제 글자 입력(한글 입력기)을 켜요.
// - 처음에는 검은 화면에서 밝아지고, 무엇을 고르면 어두워진 뒤 끝나요.
// 창을 닫거나 --max-frames에 닿으면 "게임 끄기"로 끝나요.

#include "game/ui/title_screen.hpp"

namespace wind::client {

struct AppContext;

class TitleScene {
public:
    explicit TitleScene(AppContext& app) : app_(app) {}

    // 고를 때까지 타이틀을 보여 주고, 고른 것을 돌려줘요
    [[nodiscard]] game::TitleChoice run();

    // 연출 값 (docs/VISUALS.md "타이틀 화면")
    static constexpr float kFadeInSeconds = 0.8f;    // 처음 검은 화면에서 밝아지는 시간
    static constexpr float kFadeOutSeconds = 0.5f;   // 고른 뒤 어두워지는 시간

private:
    AppContext& app_;
};

}  // namespace wind::client
