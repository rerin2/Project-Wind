#pragma once

// 이 파일은 무엇을 하나요?
// 마을 사람 머리 위에 뜨는 퀘스트 표시의 종류예요. (18d)
// 값 순서는 표시 그림(npcs/quest_marks.bmp)의 칸 순서보다 하나 커요 (None은 그림이 없어요).

#include <cstdint>

namespace wind::game {

enum class QuestMark : std::uint8_t {
    None,    // 표시 없음
    Offer,   // "!" 새 퀘스트를 줄 수 있어요
    Reward,  // "?" 다 이룬 퀘스트의 보상을 줄 거예요
};

}  // namespace wind::game
