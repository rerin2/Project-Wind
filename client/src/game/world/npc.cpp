// 이 파일은 무엇을 하나요?
// 맵의 NPC 자리마다 설명·대화·상점 파일을 읽는 곳이에요.

#include "game/world/npc.hpp"

#include "engine/map/coordinates.hpp"

#include "wind/content/dialogue_loader.hpp"
#include "wind/content/error_list.hpp"
#include "wind/content/npc_loader.hpp"
#include "wind/content/shop_loader.hpp"
#include "wind/log.hpp"

#include <utility>

namespace wind::game {

std::vector<Npc> load_npcs(const std::filesystem::path& content_root, const world::MapData& map) {
    std::vector<Npc> npcs;
    for (const auto& entity : map.entities) {
        if (entity.type != world::EntityType::Npc) continue;  // 마을 사람만
        auto data = content::load_npc_file(content_root, entity.data);
        if (!data.ok()) {
            content::log_content_errors("npc " + entity.data, data.errors);
            log::warn("NPC '{}' skipped: bad data file '{}'", entity.id, entity.data);
            continue;
        }
        auto dialogue = content::load_dialogue_file(content_root, data.value->dialogue);
        if (!dialogue.ok()) {
            content::log_content_errors("dialogue " + data.value->dialogue, dialogue.errors);
            log::warn("NPC '{}' skipped: bad dialogue file '{}'", entity.id, data.value->dialogue);
            continue;
        }
        std::optional<shop::ShopData> shop;
        if (!data.value->shop.empty()) {  // 상점 주인 (18b)
            auto loaded = content::load_shop_file(content_root, data.value->shop);
            if (!loaded.ok()) {
                content::log_content_errors("shop " + data.value->shop, loaded.errors);
                log::warn("NPC '{}' skipped: bad shop file '{}'", entity.id, data.value->shop);
                continue;
            }
            shop = std::move(*loaded.value);
        }
        npcs.push_back({entity.id, std::move(*data.value), std::move(*dialogue.value),
                        engine::tile_feet(entity.tile, map.tile_size), std::move(shop)});
    }
    return npcs;
}

}  // namespace wind::game
