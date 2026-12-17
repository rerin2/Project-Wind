// 이 파일은 무엇을 하나요?
// 저장 맞추기의 실제 순서예요: 이름 → 자리 → 흔적 → 아이템 → 마술 칸 → 퀘스트 (save_repair.hpp 설명 참고).

#include "game/save/save_repair.hpp"

#include "engine/map/coordinates.hpp"
#include "game/combat/spell_shelf.hpp"
#include "game/save/wake_place.hpp"

#include "wind/content/map_loader.hpp"
#include "wind/items/item_catalog.hpp"
#include "wind/quest/quest_catalog.hpp"
#include "wind/save/save_fields.hpp"

#include <algorithm>
#include <optional>
#include <utility>

namespace wind::game {
namespace {

// 맵 위 이 자리가 막혔나요? 맵을 못 읽으면 "모름"(false): 그건 확인 단계가 손상으로 알려요
bool is_blocked(const std::filesystem::path& root, const std::string& map_path, float x, float y) {
    const auto map = content::load_map_file(root, map_path);
    if (!map.ok()) return false;
    const auto& data = map.value->map;
    return !data.is_walkable(engine::world_to_tile({x, y}, data.tile_size));
}

// 주인공 자리: 맵이 없어졌거나(빈 글자) 벽 속이면 안전한 자리로 옮겨요
void repair_position(save::SaveData& data, const SaveContent& content, std::string_view start_map,
                     std::vector<std::string>& notes) {
    auto& at = data.position;
    if (!at.map.empty() && !is_blocked(content.content_root, at.map, at.x, at.y)) return;
    std::vector<std::pair<std::string, std::string>> choices;  // (맵, 등장 자리) 좋은 순서대로
    if (data.last_cushion) choices.emplace_back(data.last_cushion->map, data.last_cushion->id);
    if (!at.map.empty()) choices.emplace_back(at.map, "default");
    choices.emplace_back(std::string(start_map), "default");
    for (const auto& [map, spawn] : choices) {
        const auto feet = start_feet(content.content_root, map, spawn);
        if (!feet) continue;  // 이 자리도 없어졌으면 다음 것
        notes.push_back("position moved to " + map + " (" + spawn + ")");
        at = {map, feet->x, feet->y};
        return;
    }
}

// 한 칸 상한까지만 남기고 나머지를 상한 크기 묶음들로 나눠 돌려줘요
std::vector<items::ItemStack> split_excess(items::ItemStack& stack, const items::ItemCatalog& catalog) {
    std::vector<items::ItemStack> rest;
    const auto* def = catalog.find(stack.item_id);
    if (def == nullptr || def->max_stack < 1) return rest;
    while (stack.count > def->max_stack) {
        const auto moved = std::min(def->max_stack, stack.count - def->max_stack);
        rest.push_back({stack.item_id, moved});
        stack.count -= moved;
    }
    return rest;
}

// 이 맵의 바닥 아이템 묶음 (없으면 만들어요)
save::SavedMapLoot& loot_on(save::SaveData& data, const std::string& map) {
    for (auto& loot : data.ground) {
        if (loot.map == map) return loot;
    }
    data.ground.push_back({map, {}});
    return data.ground.back();
}

// 이 묶음을 상한대로 나누면 모두 몇 묶음인가요? (모르는 아이템은 안 나눠요)
std::size_t pieces(const items::ItemStack& stack, const items::ItemCatalog& catalog) {
    const auto* def = catalog.find(stack.item_id);
    if (def == nullptr || def->max_stack < 1) return 1;
    return static_cast<std::size_t>((stack.count + def->max_stack - 1) / def->max_stack);  // 올림 나눗셈
}

// 나눈 뒤에도 맵마다 바닥 아이템이 저장 상한 안인가요? 넘으면 다음부터 저장이 안 되니 미리 세요
bool split_fits(const save::SaveData& data, const items::ItemCatalog& catalog) {
    std::size_t free = 0;
    std::size_t spill = 0;  // 가방에서 넘칠 묶음 수
    for (const auto& slot : data.bag) {
        if (slot) spill += pieces(*slot, catalog) - 1;
        else ++free;
    }
    spill = spill > free ? spill - free : 0;  // 빈 칸이 먼저 받아요
    if (spill > save::kMaxGroundItems) return false;
    return std::all_of(data.ground.begin(), data.ground.end(), [&](const save::SavedMapLoot& loot) {
        std::size_t total = loot.map == data.position.map ? spill : 0;
        for (const auto& item : loot.items) total += pieces(item.stack, catalog);
        return total <= save::kMaxGroundItems;
    });
}

// 한 칸 상한이 줄었을 때: 바닥은 그 자리에서 나누고, 가방은 빈 칸 → 발밑 순서로 옮겨요
void repair_stacks(save::SaveData& data, const items::ItemCatalog& catalog, std::vector<std::string>& notes) {
    if (!split_fits(data, catalog)) return;  // 너무 많으면 손대지 않아요: 확인이 손상으로 알려요
    for (auto& loot : data.ground) {
        std::vector<save::SavedGroundItem> extra;
        for (auto& item : loot.items) {
            for (auto& stack : split_excess(item.stack, catalog)) extra.push_back({std::move(stack), item.x, item.y});
        }
        loot.items.insert(loot.items.end(), extra.begin(), extra.end());
    }
    std::vector<items::ItemStack> excess;
    for (auto& slot : data.bag) {
        if (!slot) continue;
        for (auto& stack : split_excess(*slot, catalog)) excess.push_back(std::move(stack));
    }
    for (auto& stack : excess) {
        notes.push_back("stack of " + stack.item_id + " was above the new limit; " + std::to_string(stack.count) + " moved");
        const auto free = std::find_if(data.bag.begin(), data.bag.end(), [](const auto& slot) { return !slot; });
        if (free != data.bag.end()) {
            *free = std::move(stack);
        } else {
            loot_on(data, data.position.map).items.push_back({std::move(stack), data.position.x, data.position.y});
        }
    }
}

// 이제 쓸 수 없는 것이 든 단축 칸·마술 칸을 비워요 (모르는 이름은 그대로 둬서 확인이 잡게 해요)
void repair_slots(save::SaveData& data, const SaveContent& content, std::vector<std::string>& notes) {
    for (auto& id : data.quick_slots) {
        const auto* def = id.empty() ? nullptr : content.catalog.find(id);
        if (def == nullptr || def->use) continue;
        notes.push_back("quick slot cleared: " + id + " is not usable any more");
        id.clear();
    }
    const int intelligence = data.stats[progression::StatId::Intelligence];
    for (auto& id : data.spell_slots) {
        if (id.empty() || !content.spells.load(content.content_root, id)) continue;
        if (content.spells.find(id)->intelligence_required <= intelligence) continue;
        notes.push_back("spell slot cleared: " + id + " needs more intelligence now");
        id.clear();
    }
}

// 퀘스트의 목표가 바뀌었을 때 (18c): 목표 수를 맞추고, 필요한 개수를 넘지 않게 하고, 다 이뤘는지 다시 정해요.
// 보상을 받은 퀘스트는 건드리지 않아요. 모르는 퀘스트는 그대로 둬서 확인이 잡게 해요
void repair_quests(save::SaveData& data, const quest::QuestCatalog& catalog, std::vector<std::string>& notes) {
    for (auto& [id, entry] : data.quests) {
        const auto* quest = catalog.find(id);
        if (quest == nullptr || entry.state == quest::QuestState::RewardClaimed) continue;
        auto fixed = entry;
        fixed.counts.resize(quest->targets.size(), 0);
        bool done = true;
        for (std::size_t i = 0; i < fixed.counts.size(); ++i) {
            fixed.counts[i] = std::min(fixed.counts[i], quest->targets[i].count);
            done = done && fixed.counts[i] == quest->targets[i].count;
        }
        fixed.state = done ? quest::QuestState::Completed : quest::QuestState::Active;
        if (fixed == entry) continue;
        notes.push_back("quest " + id + " was matched to its new goals");
        entry = std::move(fixed);
    }
}

}  // namespace

void repair_save(save::SaveData& data, const SaveContent& content, const save::SaveAliases& aliases,
                 std::string_view start_map, std::vector<std::string>& notes) {
    save::apply_aliases(data, aliases, notes);
    repair_position(data, content, start_map, notes);  // 넘친 아이템을 발밑에 놓기 전에 자리부터
    if (data.rune_trace &&
        is_blocked(content.content_root, data.rune_trace->map, data.rune_trace->x, data.rune_trace->y)) {
        save::refund_trace(data, notes);
    }
    repair_stacks(data, content.catalog, notes);
    repair_slots(data, content, notes);
    repair_quests(data, content.quests, notes);
}

}  // namespace wind::game
