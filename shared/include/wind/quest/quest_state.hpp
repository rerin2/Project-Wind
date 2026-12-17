#pragma once

// 이 파일은 무엇을 하나요?
// 퀘스트가 지금 어디까지 왔는지를 나타내는 이름표예요. (명세 11.2, 18c)
// 잠김 → 받을 수 있음 → 하는 중 → 다 이룸(보상 받기 전) → 보상 받음 (끝)
// 저장 파일과 대화 파일은 글자로 적으니, 글자 ⇄ 이름표 바꾸기도 여기 있어요.

#include <array>
#include <cstdint>
#include <optional>
#include <string_view>
#include <utility>

namespace wind::quest {

enum class QuestState : std::uint8_t {
    Locked,         // 앞 퀘스트를 아직 안 끝냈어요
    Available,      // 받을 수 있어요
    Active,         // 하는 중
    Completed,      // 다 이뤘어요. 맡긴 사람에게 가면 보상을 받아요
    RewardClaimed,  // 보상까지 받았어요 (다시 바뀌지 않아요)
};

inline constexpr std::array<std::pair<QuestState, std::string_view>, 5> kQuestStateKeys{{
    {QuestState::Locked, "locked"},
    {QuestState::Available, "available"},
    {QuestState::Active, "active"},
    {QuestState::Completed, "completed"},
    {QuestState::RewardClaimed, "reward_claimed"},
}};

// 이름표 → 글자
[[nodiscard]] constexpr std::string_view quest_state_key(QuestState state) {
    return kQuestStateKeys[static_cast<std::size_t>(state)].second;
}

// 글자 → 이름표. 모르는 글자면 nullopt
[[nodiscard]] constexpr std::optional<QuestState> quest_state_from(std::string_view key) {
    for (const auto& [state, text] : kQuestStateKeys) {
        if (text == key) return state;
    }
    return std::nullopt;
}

}  // namespace wind::quest
