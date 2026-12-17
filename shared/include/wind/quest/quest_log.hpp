#pragma once

// 이 파일은 무엇을 하나요?
// 주인공의 퀘스트 공책이에요. (명세 11.2, 18c) 받은 퀘스트마다 상태와 "몇 개 했나"를 적어요.
// - 상태는 한 방향으로만 가요: 받을 수 있음 → 하는 중 → 다 이룸 → 보상 받음.
//   예외는 수집뿐: 가방의 물건을 팔거나 버리면 "다 이룸"에서 "하는 중"으로 돌아가요.
// - 보상을 받은 퀘스트는 다시 받을 수도, 다시 보상을 받을 수도 없어요.
// - 바뀐 일은 events에 모아 둬요 (화면 알림용, 저장하지 않아요).
// 보상을 실제로 주는 일은 quest_reward의 claim_reward가 해요.

#include "wind/quest/quest_catalog.hpp"
#include "wind/quest/quest_state.hpp"

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace wind::items {
class Inventory;
}

namespace wind::quest {

// 공책 한 줄
struct QuestEntry {
    QuestState state = QuestState::Active;  // Active, Completed, RewardClaimed 중 하나
    std::vector<std::int32_t> counts;       // 목표마다 한 개수 (보상을 받으면 비워요)
    friend bool operator==(const QuestEntry&, const QuestEntry&) = default;
};

// 방금 일어난 일 하나 (화면 알림용)
struct QuestEvent {
    enum class Kind : std::uint8_t { Accepted, Progress, Completed, Claimed };
    Kind kind = Kind::Accepted;
    std::string quest;
    std::size_t target = 0;  // Progress: 몇 번째 목표
    std::int32_t count = 0;  // Progress: 지금 개수
};

class QuestLog {
public:
    using Entries = std::map<std::string, QuestEntry, std::less<>>;

    [[nodiscard]] QuestState state(const QuestData& quest) const;
    // target번째 목표를 지금까지 한 개수 (안 받았으면 0, 보상까지 받았으면 다 한 개수)
    [[nodiscard]] std::int32_t count(const QuestData& quest, std::size_t target) const;

    // 퀘스트를 받아요. 받을 수 있는 상태가 아니면 아무것도 안 바뀌고 false
    bool accept(const QuestData& quest);
    // 처치·대화·방문이 한 번 있었어요: 그것을 기다리는 "하는 중" 퀘스트의 개수를 올려요
    void record(const QuestCatalog& catalog, QuestKind kind, std::string_view id);
    // 수집 퀘스트의 개수를 가방과 맞춰요 (늘 가방에 있는 만큼이에요)
    void sync_items(const QuestCatalog& catalog, const items::Inventory& bag);
    // 다 이룬 퀘스트를 "보상 받음"으로. 아니면 false (claim_reward만 불러요)
    bool mark_claimed(const QuestData& quest);

    // 저장용: 모든 줄 보기와 되살리기 (되살리면 알림은 비워요)
    [[nodiscard]] const Entries& entries() const { return entries_; }
    void restore(Entries entries);
    // 지난번 뒤로 일어난 일들을 꺼내요
    [[nodiscard]] std::vector<QuestEvent> take_events() { return std::exchange(events_, {}); }

private:
    // 개수를 value로 바꾸고, 알림을 적고, 다 이뤘는지 다시 봐요
    void set_count(const QuestData& quest, QuestEntry& entry, std::size_t target, std::int32_t value);

    Entries entries_;                 // 받은 적 있는 퀘스트만
    std::vector<QuestEvent> events_;
};

}  // namespace wind::quest
