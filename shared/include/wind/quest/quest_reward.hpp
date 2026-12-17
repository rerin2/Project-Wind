#pragma once

// 이 파일은 무엇을 하나요?
// 퀘스트 보상 받기 규칙이에요. (명세 11.2, 18c) "전부 성공 또는 전부 실패"예요.
// 순서: 다 이뤘나 → 모은 물건 건네기(수집) → 보상이 가방과 지갑에 다 들어가나 → 한꺼번에 바꾸기.
// 하나라도 안 되면 퀘스트·가방·룬 모두 그대로라서, 나중에 다시 받을 수 있어요.

#include <cstdint>

namespace wind::items {
class Inventory;
class ItemCatalog;
}  // namespace wind::items
namespace wind::progression {
class RuneWallet;
}

namespace wind::quest {

class QuestLog;
struct QuestData;

enum class ClaimResult : std::uint8_t {
    Done,
    NotCompleted,  // 아직 안 이뤘거나, 이미 받았거나, 모은 물건이 모자라요
    BagFull,       // 보상 아이템이 가방에 안 들어가요
    WalletFull,    // 룬이 지갑 상한을 넘어요
};

ClaimResult claim_reward(const QuestData& quest, QuestLog& log, progression::RuneWallet& wallet, items::Inventory& bag,
                         const items::ItemCatalog& catalog);

}  // namespace wind::quest
