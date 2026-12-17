// 이 파일은 무엇을 하나요?
// 퀘스트 보상 받기: 가방 사본에서 먼저 다 해 보고, 모두 되면 진짜 가방과 바꿔요.

#include "wind/quest/quest_reward.hpp"

#include "wind/items/inventory.hpp"
#include "wind/items/item_catalog.hpp"
#include "wind/progression/rune_wallet.hpp"
#include "wind/quest/quest_log.hpp"

#include <utility>

namespace wind::quest {

ClaimResult claim_reward(const QuestData& quest, QuestLog& log, progression::RuneWallet& wallet, items::Inventory& bag,
                         const items::ItemCatalog& catalog) {
    if (log.state(quest) != QuestState::Completed) return ClaimResult::NotCompleted;
    items::Inventory next = bag;  // 사본: 실패하면 그냥 버려요
    if (quest.kind == QuestKind::Collect) {  // 모은 물건을 먼저 건네요 (그만큼 보상 자리가 생겨요)
        for (const auto& target : quest.targets) {
            if (!next.try_remove(target.id, target.count)) return ClaimResult::NotCompleted;
        }
    }
    for (const auto& item : quest.reward.items) {
        if (!next.try_add(catalog, item.item_id, item.count)) return ClaimResult::BagFull;
    }
    if (quest.reward.runes > progression::RuneWallet::kMax - wallet.amount()) return ClaimResult::WalletFull;
    if (!log.mark_claimed(quest)) return ClaimResult::NotCompleted;
    // 여기부터는 실패하지 않아요
    bag = std::move(next);
    (void)wallet.add(quest.reward.runes);
    return ClaimResult::Done;
}

}  // namespace wind::quest
