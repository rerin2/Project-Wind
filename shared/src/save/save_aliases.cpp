// 이 파일은 무엇을 하나요?
// 저장 속 옛 이름 바꾸기. 바꾼 뒤에도 저장 규칙(목록에 같은 이름이 두 번 나오지 않기 등)이 지켜지게 해요.

#include "wind/save/save_aliases.hpp"

#include "wind/progression/rune_wallet.hpp"

#include <algorithm>
#include <string_view>
#include <utility>

namespace wind::save {
namespace {

// 이름 하나를 표대로 바꿔요. 없앤 이름이면 빈 글자가 돼요. 표에 없으면 그대로.
void rename(std::string& name, const SaveAliases::Table& table, std::string_view kind, std::vector<std::string>& notes) {
    const auto it = table.find(name);
    if (it == table.end()) return;
    const std::string next = it->second.value_or(std::string{});
    notes.push_back(std::string(kind) + " " + name + (next.empty() ? " was removed" : " is now " + next));
    name = next;
}

// 이름 목록 바꾸기: 없앤 것은 빼고, 바꾼 뒤 같아진 이름은 앞의 것만 남겨요
void rename_list(std::vector<std::string>& list, const SaveAliases::Table& table, std::string_view kind,
                 std::vector<std::string>& notes) {
    std::vector<std::string> kept;
    for (auto& name : list) {
        rename(name, table, kind, notes);
        if (!name.empty() && std::find(kept.begin(), kept.end(), name) == kept.end()) kept.push_back(std::move(name));
    }
    list = std::move(kept);
}

// 칸 묶음 바꾸기(마술 칸, 단축 칸): 자리는 그대로, 같아진 이름은 뒤 칸을 비워요
template <typename Slots>
void rename_slots(Slots& slots, const SaveAliases::Table& table, std::string_view kind, std::vector<std::string>& notes) {
    for (auto it = slots.begin(); it != slots.end(); ++it) {
        rename(*it, table, kind, notes);
        if (!it->empty() && std::find(slots.begin(), it, *it) != it) it->clear();
    }
}

void rename_items(SaveData& data, const SaveAliases::Table& table, std::vector<std::string>& notes) {
    for (auto& slot : data.bag) {
        if (!slot) continue;
        rename(slot->item_id, table, "item", notes);
        if (slot->item_id.empty()) slot.reset();  // 없앤 아이템: 빈 칸
    }
    for (auto& id : data.equipment) rename(id, table, "item", notes);
    rename_slots(data.quick_slots, table, "item", notes);
    for (auto& loot : data.ground) {
        for (auto& item : loot.items) rename(item.stack.item_id, table, "item", notes);
        std::erase_if(loot.items, [](const SavedGroundItem& item) { return item.stack.item_id.empty(); });
    }
}

// 퀘스트: 없앤 것은 빼고, 두 퀘스트가 하나로 합쳐졌으면 더 나아간 쪽을 남겨요 (보상을 두 번 받지 않게, 18c)
void rename_quests(SaveData& data, const SaveAliases::Table& table, std::vector<std::string>& notes) {
    quest::QuestLog::Entries kept;
    for (auto& [old_id, entry] : data.quests) {
        std::string id = old_id;
        rename(id, table, "quest", notes);
        if (id.empty()) continue;
        const auto it = kept.find(id);
        if (it == kept.end()) kept.emplace(std::move(id), std::move(entry));
        else if (it->second.state < entry.state) it->second = std::move(entry);
    }
    data.quests = std::move(kept);
}

void rename_maps(SaveData& data, const SaveAliases::Table& table, std::vector<std::string>& notes) {
    rename(data.position.map, table, "map", notes);
    if (data.last_cushion) {
        rename(data.last_cushion->map, table, "map", notes);
        if (data.last_cushion->map.empty()) data.last_cushion.reset();
    }
    if (data.rune_trace) {
        rename(data.rune_trace->map, table, "map", notes);
        if (data.rune_trace->map.empty()) refund_trace(data, notes);
    }
    // 바닥 아이템: 없앤 맵은 지우고, 두 맵이 하나로 합쳐졌으면 묶음도 합쳐요 (맵마다 하나만 있어야 해요)
    std::vector<SavedMapLoot> kept;
    for (auto& loot : data.ground) {
        rename(loot.map, table, "map", notes);
        if (loot.map.empty()) continue;
        const auto same = std::find_if(kept.begin(), kept.end(), [&](const SavedMapLoot& k) { return k.map == loot.map; });
        if (same == kept.end()) {
            kept.push_back(std::move(loot));
        } else {
            same->items.insert(same->items.end(), loot.items.begin(), loot.items.end());
        }
    }
    data.ground = std::move(kept);
}

}  // namespace

void apply_aliases(SaveData& data, const SaveAliases& aliases, std::vector<std::string>& notes) {
    rename_items(data, aliases.items, notes);
    rename_list(data.learned_spells, aliases.spells, "spell", notes);
    rename_slots(data.spell_slots, aliases.spells, "spell", notes);
    rename_list(data.discovered_cushions, aliases.cushions, "cushion", notes);
    if (data.last_cushion) {
        rename(data.last_cushion->id, aliases.cushions, "cushion", notes);
        if (data.last_cushion->id.empty()) data.last_cushion.reset();  // 쉰 적 없는 것처럼 (맵 기본 자리에서 부활)
    }
    rename_quests(data, aliases.quests, notes);
    rename_maps(data, aliases.maps, notes);
}

void refund_trace(SaveData& data, std::vector<std::string>& notes) {
    if (!data.rune_trace) return;
    data.runes = std::min(progression::RuneWallet::kMax, data.runes + data.rune_trace->amount);
    notes.push_back("rune trace is out of reach; " + std::to_string(data.rune_trace->amount) + " runes returned");
    data.rune_trace.reset();
}

}  // namespace wind::save
