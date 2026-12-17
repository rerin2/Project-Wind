#pragma once

// 이 파일은 무엇을 하나요?
// 대화 하나의 내용(대본)이에요. (명세 11.1, 18a)
// 대본은 "마디"(노드) 여러 개로 되어 있어요. 마디 하나 = 대화창에 한 번에 보이는 말 + 그다음 갈 곳.
//   - 선택지가 없는 마디: 확인을 누르면 next로 가요. next가 없으면 대화가 끝나요.
//   - 선택지가 있는 마디: 고른 선택지의 next로 가요. 그 선택지에 next가 없으면 대화가 끝나요.
// 파일에는 마디 이름(글자)으로 적지만, 읽을 때 번호로 바꿔 둬서 게임 중에는 끊긴 연결이 있을 수 없어요.
// 끝나는 마디에 opens_shop이 있으면, 대화가 닫히며 그 사람의 상점이 열려요 (18b).
// 퀘스트와 이어지는 곳 (18c):
//   - 시작 고르기(starts): 퀘스트 상태에 따라 다른 마디에서 시작해요. 위에서부터 처음 맞는 것, 없으면 start.
//   - 조건 있는 선택지(when): 퀘스트가 그 상태일 때만 보여요.
//   - 마디의 결과(action): 그 마디가 나올 때 퀘스트를 받거나 보상을 받아요. 보상을 못 받으면 대신 if_full 마디로 가요.
// 순수한 값만 담아서 그림·SDL과 상관없어요.

#include "wind/quest/quest_state.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace wind::story {

// "이 퀘스트가 이 상태일 때만" (18c)
struct QuestCondition {
    std::string quest;
    quest::QuestState state = quest::QuestState::Available;
};

// 마디가 나올 때 일어나는 일 (18c)
enum class DialogueAction : std::uint8_t { None, AcceptQuest, ClaimReward };

// 고를 수 있는 대답 하나
struct DialogueChoice {
    std::string text;                 // 보여 줄 글
    std::optional<std::size_t> next;  // 고르면 갈 마디 번호 (없으면 대화 끝)
    std::optional<QuestCondition> when = std::nullopt;  // 이때만 보여요 (없으면 늘, 18c)
};

// 대화 한 마디
struct DialogueNode {
    std::string id;                       // 마디 이름 (파일 안에서 하나뿐)
    std::string text;                     // 하는 말
    std::optional<std::size_t> next;      // 다음 마디 번호 (없으면 대화 끝). 선택지가 있으면 쓰지 않아요
    std::vector<DialogueChoice> choices;  // 선택지 (없거나 2~4개)
    bool opens_shop = false;              // 이 마디에서 대화가 끝나면 상점을 열어요 (18b, 끝나는 마디에만)
    DialogueAction action = DialogueAction::None;         // 이 마디가 나올 때 할 일 (18c)
    std::string quest;                                     // action의 퀘스트 id
    std::optional<std::size_t> if_full = std::nullopt;     // 보상을 못 받으면 대신 갈 마디 (ClaimReward에만)
};

// 퀘스트 상태에 따른 시작 마디 (18c)
struct DialogueStart {
    QuestCondition when;
    std::size_t node = 0;
};

// 대화 하나 (content/dialogue/*.json)
struct Dialogue {
    std::string id;
    std::size_t start = 0;            // 처음 마디 번호 (starts가 모두 안 맞을 때)
    std::vector<DialogueNode> nodes;  // 하나 이상
    std::vector<DialogueStart> starts = {};  // 위에서부터 먼저 맞는 것 (18c)
};

}  // namespace wind::story
