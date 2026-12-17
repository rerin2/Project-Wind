// 이 파일은 무엇을 하나요?
// 깨어날 자리 구하기: 부활할 곳 -> 그 맵 파일 읽기 -> 시작 칸 -> 발 위치.

#include "game/save/wake_place.hpp"

#include "engine/map/coordinates.hpp"
#include "game/progression/hero_progress.hpp"
#include "game/world/start_place.hpp"
#include "game/world/travel_targets.hpp"

#include "wind/content/error_list.hpp"
#include "wind/content/map_loader.hpp"
#include "wind/log.hpp"

namespace wind::game {

std::optional<HeroPlace> wake_place(const std::filesystem::path& content_root, const HeroProgress& progress,
                                    std::string_view current_map, int full_hp, float full_mp) {
    // 1) 부활할 곳: 마지막 쿠션(맵·쿠션 id), 없으면 지금 맵의 "default" (실제 부활과 같은 함수)
    const world::MapExit target = respawn_target(progress, current_map);
    // 2) 그 맵에서 발 위치 구하기. HP·MP는 가득
    const auto feet = start_feet(content_root, target.to_map, target.to_spawn);
    if (!feet) return std::nullopt;
    return HeroPlace{target.to_map, *feet, full_hp, full_mp};
}

std::optional<engine::Vec2> start_feet(const std::filesystem::path& content_root, std::string_view map_path,
                                       std::string_view spawn_id) {
    // 1) 맵 파일을 읽어요 (콘텐츠 폴더 안으로 막는 검사는 로더가 해요)
    auto map = content::load_map_file(content_root, map_path);
    if (!map.ok()) {
        content::log_content_errors("wake map " + std::string(map_path), map.errors);
        return std::nullopt;
    }
    // 2) 시작 칸: 필드를 만들 때와 같은 순서로 찾아요 (그래서 불러오면 실제 부활 자리와 같은 곳)
    const auto& data = map.value->map;
    const auto start = find_start(data, load_cushions(data), spawn_id);
    if (!start) {
        log::error("Wake place '{}' not found in map '{}'", spawn_id, map_path);
        return std::nullopt;
    }
    return engine::tile_feet(start->tile, data.tile_size);  // 칸 -> 발 위치 (칸 가운데 아래쪽)
}

}  // namespace wind::game
