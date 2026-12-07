#pragma once

// 이 파일은 무엇을 하나요?
// 타이틀 화면의 로고와 첫 메뉴를 그려요. (명세 13.1, 17a)
// - 로고 "Project WIND": 위에서 살짝 내려오며(OutBack) 나타나고, 아래 금빛 줄이 가운데서 양쪽으로 뻗어요.
//   다 나타난 뒤에는 금빛 반짝임이 로고 위를 천천히 지나가요.
// - 메뉴 버튼 네 개: 로고 다음에 아래에서 올라오며 나타나요. 흐린 버튼은 고를 수 없어요.
// - 맨 아래: 키 안내와 게임 버전.
// 무엇을 그릴지는 game::TitleScreen이 정하고, 여기서는 보기만 해요.

#include "engine/core/math.hpp"

namespace wind::engine {
class UiPainter;
}

namespace wind::game {
class TitleScreen;
}

namespace wind::client {

// 배경을 살짝 어둡게 덮어 글이 잘 보이게 해요 (위아래가 더 어두운 띠)
void draw_title_shade(engine::UiPainter& painter, engine::Vec2 screen);
// 로고 (진행 정도는 title이 알려 줘요). alpha: 다른 페이지가 위에 있으면 흐리게
void draw_title_logo(engine::UiPainter& painter, engine::Vec2 screen, const game::TitleScreen& title, float alpha);
// 첫 메뉴 버튼 네 개와 아래 키 안내
void draw_title_menu(engine::UiPainter& painter, engine::Vec2 screen, const game::TitleScreen& title);

}  // namespace wind::client
