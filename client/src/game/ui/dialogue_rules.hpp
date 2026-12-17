#pragma once

// 이 파일은 무엇을 하나요?
// 대화창(DialogueBox)이 바깥 세상에 묻는 두 가지 질문이에요. (18c)
// 대화창은 퀘스트를 몰라요. "이 조건이 맞아?", "이 일을 해 줘"라고 묻기만 하고, 답은 QuestKeeper가 해요.

#include "wind/story/dialogue.hpp"

namespace wind::game {

class DialogueRules {
public:
    virtual ~DialogueRules() = default;
    // 퀘스트가 이 상태인가요? (시작 마디 고르기, 보이는 선택지 고르기)
    [[nodiscard]] virtual bool holds(const story::QuestCondition& condition) const = 0;
    // 이 마디의 일(퀘스트 받기·보상 받기)을 해요. 못 했으면 false (대화창은 if_full 마디로 가요)
    virtual bool run(const story::DialogueNode& node) = 0;
};

}  // namespace wind::game
