#pragma once

// 이 파일은 무엇을 하나요?
// 일시정지 메뉴 "퀘스트" 탭 그리기 (명세 11.2, 18d, 보기만).
// - 위: 받은 퀘스트 목록. 오른쪽에 "보상 받기" / "3/10" / "끝". 고른 줄은 금빛, 끝난 줄은 흐리게
// - 아래: 고른 퀘스트의 할 일, 목표마다 한 개수, 보상
// 무엇을 어떤 순서로 보여 줄지는 game::quest_rows가 정해요.

#include <cstddef>

namespace wind::game {
class QuestKeeper;
}

namespace wind::client {

struct MenuPage;

void draw_quest_page(const MenuPage& page, const game::QuestKeeper& quests, std::size_t focused_row);

}  // namespace wind::client
