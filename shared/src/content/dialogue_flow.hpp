#pragma once

// 이 파일은 무엇을 하나요?
// 대화의 길 검사예요 (대화 읽기만 써요, 18a에서 만들고 18c에 떼어 냈어요). 이런 대화를 거절해요:
// - 아무도 안 가는 마디, 끝낼 수 없는 마디
// - 조건 때문에 선택지가 하나도 안 남거나, 네 개보다 많이 보일 수 있는 마디 (18c)
// - "보상을 못 받으면" 간 마디가 또 퀘스트 일을 하는 것 (빙빙 돌지 않게, 18c)

#include "wind/content/error_list.hpp"
#include "wind/story/dialogue.hpp"

#include <string>

namespace wind::content {

void check_dialogue_flow(const story::Dialogue& dialogue, const std::string& file, ErrorList& errors);

}  // namespace wind::content
