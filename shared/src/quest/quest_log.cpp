// 이 파일은 무엇을 하나요?
// 퀘스트 공책: 받기, 개수 올리기, 가방과 맞추기.

#include "wind/quest/quest_log.hpp"

#include "wind/items/inventory.hpp"

#include <algorithm>

namespace wind::quest {
namespace {

// 목표를 모두 채웠나요?
bool all_done(const QuestData& quest, const QuestEntry& entry) {
    for (std::size_t i = 0; i < quest.targets.size(); ++i) {
        if (entry.counts[i] < quest.targets[i].count) return false;
    }
    return true;
}

// 아직 개수를 세는 줄인가요? (저장이 이상해도 칸 밖을 읽지 않게 목표 수도 봐요)
bool counting(const QuestData& quest, const QuestEntry& entry) {
    return entry.state != QuestState::RewardClaimed && entry.counts.size() == quest.targets.size();
}

}  // namespace

QuestState QuestLog::state(const QuestData& quest) const {
    if (const auto it = entries_.find(quest.id); it != entries_.end()) return it->second.state;
    if (quest.after.empty()) return QuestState::Available;
    const auto before = entries_.find(quest.after);  // 앞 퀘스트의 보상까지 받아야 열려요
    const bool open = before != entries_.end() && before->second.state == QuestState::RewardClaimed;
    return open ? QuestState::Available : QuestState::Locked;
}

std::int32_t QuestLog::count(const QuestData& quest, std::size_t target) const {
    const auto it = entries_.find(quest.id);
    if (it == entries_.end() || target >= quest.targets.size()) return 0;
    if (it->second.state == QuestState::RewardClaimed) return quest.targets[target].count;
    return target < it->second.counts.size() ? it->second.counts[target] : 0;
}

bool QuestLog::accept(const QuestData& quest) {
    if (state(quest) != QuestState::Available) return false;
    entries_[quest.id] = {QuestState::Active, std::vector<std::int32_t>(quest.targets.size(), 0)};
    events_.push_back({QuestEvent::Kind::Accepted, quest.id});
    return true;
}

void QuestLog::set_count(const QuestData& quest, QuestEntry& entry, std::size_t target, std::int32_t value) {
    const std::int32_t before = entry.counts[target];
    if (value == before) return;
    entry.counts[target] = value;
    if (value > before) events_.push_back({QuestEvent::Kind::Progress, quest.id, target, value});
    const bool done = all_done(quest, entry);
    if (done && entry.state == QuestState::Active) events_.push_back({QuestEvent::Kind::Completed, quest.id});
    entry.state = done ? QuestState::Completed : QuestState::Active;
}

void QuestLog::record(const QuestCatalog& catalog, QuestKind kind, std::string_view id) {
    for (const auto& quest : catalog.all()) {
        if (quest.kind != kind) continue;
        const auto it = entries_.find(quest.id);
        if (it == entries_.end() || it->second.state != QuestState::Active || !counting(quest, it->second)) continue;
        for (std::size_t i = 0; i < quest.targets.size(); ++i) {
            if (quest.targets[i].id != id) continue;
            // 필요한 만큼까지만 세요 (그 뒤로는 그대로)
            set_count(quest, it->second, i, std::min(it->second.counts[i] + 1, quest.targets[i].count));
        }
    }
}

void QuestLog::sync_items(const QuestCatalog& catalog, const items::Inventory& bag) {
    for (const auto& quest : catalog.all()) {
        if (quest.kind != QuestKind::Collect) continue;
        const auto it = entries_.find(quest.id);
        if (it == entries_.end() || !counting(quest, it->second)) continue;
        for (std::size_t i = 0; i < quest.targets.size(); ++i) {
            const auto have = std::min<std::int64_t>(bag.count_of(quest.targets[i].id), quest.targets[i].count);
            set_count(quest, it->second, i, static_cast<std::int32_t>(have));
        }
    }
}

bool QuestLog::mark_claimed(const QuestData& quest) {
    const auto it = entries_.find(quest.id);
    if (it == entries_.end() || it->second.state != QuestState::Completed) return false;
    it->second = {QuestState::RewardClaimed, {}};
    events_.push_back({QuestEvent::Kind::Claimed, quest.id});
    return true;
}

void QuestLog::restore(Entries entries) {
    entries_ = std::move(entries);
    events_.clear();
}

}  // namespace wind::quest
