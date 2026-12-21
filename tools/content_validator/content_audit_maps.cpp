// 이 파일은 무엇을 하나요?
// 맵과 이름 바꿈 표 검사예요: 맵이 가리키는 그림·물건·출구·분위기가 모두 있는지 봐요.

#include "content_audit.hpp"

#include "wind/content/day_cycle_loader.hpp"
#include "wind/content/map_loader.hpp"
#include "wind/content/monster_loader.hpp"
#include "wind/content/training_dummy_loader.hpp"
#include "wind/content/weather_loader.hpp"
#include "wind/save/save_alias_loader.hpp"
#include "wind/world/map_reach.hpp"

#include <algorithm>
#include <utility>

namespace wind::tools {
namespace {

constexpr int kDummyFrames = 2;  // 서 있음, 쓰러짐
constexpr const char* kDefaultSpawn = "default";

// 출구가 가리킨 이름이 이 맵의 등장 자리나 쿠션인가요? (게임의 find_start와 같은 규칙)
bool has_start(const world::MapData& map, const std::string& spawn) {
    if (map.find_spawn(spawn) != nullptr) return true;
    if (spawn == kDefaultSpawn) return !map.spawn_points.empty();
    return std::any_of(map.entities.begin(), map.entities.end(), [&](const world::MapEntity& entity) {
        return entity.type == world::EntityType::SavePoint && entity.id == spawn;
    });
}

}  // namespace

void ContentAudit::check_maps() {
    std::map<std::string, std::string> ids;  // map_id → 파일 (겹치면 안 돼요)
    each_json("maps", [&](const std::string& path) {
        auto loaded = content::load_map_file(root_, path);
        take(loaded.errors);
        if (!loaded.ok()) return;
        auto& map = loaded.value->map;
        if (const auto [it, added] = ids.emplace(map.map_id, path); !added) {
            problem(path, "map_id", map.map_id + " is already used by " + it->second);
        }
        check_tiles(map, loaded.value->tileset);
        check_ambience(path, map.ambience);
        check_entities(path, map);
        check_reach(path, map);
        maps_.emplace(path, std::move(map));
    });
}

// 타일 그림이 가장 큰 타일 번호까지 들어갈 만큼 큰지, 발소리가 목록에 있는지
void ContentAudit::check_tiles(const world::MapData& map, const world::Tileset& tileset) {
    std::int64_t last = 0;
    for (const auto& tile : tileset.tiles) {
        last = std::max(last, std::int64_t{tile.id});
        need_sound(map.tileset_path, "tiles." + std::to_string(tile.id) + ".footstep", tile.footstep);
    }
    const std::int64_t rows = (last + tileset.columns - 1) / tileset.columns;  // 1번이 첫 칸, 나머지는 올림
    need_image(map.tileset_path, "image", tileset.image, std::int64_t{tileset.columns} * tileset.tile_width,
               rows * tileset.tile_height);
}

// 분위기: 떠다니는 효과, 빛 자리 효과, 음악, 하루 색, 날씨
void ContentAudit::check_ambience(const std::string& path, const world::Ambience& ambience) {
    for (const auto& fx : ambience.ambient_fx) need_effect(path, "ambience.ambient_fx", fx);
    for (const auto& fx : ambience.night_fx) need_effect(path, "ambience.night_fx", fx);
    for (const auto& light : ambience.lights) need_effect(path, "ambience.lights", light.fx);
    if (!ambience.music.empty() && !sounds_.find_music(ambience.music)) {
        problem(path, "ambience.music", "unknown music id: " + ambience.music);
    }
    if (!ambience.day_cycle.empty()) take(content::load_day_cycle_file(root_, ambience.day_cycle).errors);
    if (ambience.weather.empty()) return;
    const auto weather = content::load_weather_file(root_, ambience.weather);
    take(weather.errors);
    if (!weather.ok()) return;
    for (const auto& state : weather.value->states) {
        for (const auto& fx : state.fx) need_effect(ambience.weather, "states." + state.id, fx);
        for (const auto& fx : state.ground_fx) need_effect(ambience.weather, "states." + state.id, fx);
    }
}

// 맵에 놓은 물건: 설명 파일이 있는지, 종류에 맞는 폴더의 것인지, 쿠션 id가 게임 전체에서 하나뿐인지.
// 몬스터·주민 파일의 속 내용은 폴더를 돌 때 이미 검사했어요.
void ContentAudit::check_entities(const std::string& path, const world::MapData& map) {
    for (const auto& entity : map.entities) {
        const std::string field = "entities." + entity.id;
        switch (entity.type) {
            case world::EntityType::Monster:
                if (!entity.data.starts_with("monsters/") || !exists(entity.data)) {
                    problem(path, field, "missing monster file: " + entity.data);
                }
                break;
            case world::EntityType::Npc:
                if (!entity.data.starts_with("npcs/") || !exists(entity.data)) {
                    problem(path, field, "missing npc file: " + entity.data);
                }
                break;
            case world::EntityType::TrainingDummy: {
                const auto loaded = content::load_training_dummy_file(root_, entity.data);
                take(loaded.errors);
                if (loaded.ok()) need_strip(entity.data, loaded.value->sprite, kDummyFrames);
                break;
            }
            case world::EntityType::SavePoint:
                if (const auto [it, added] = cushions_.emplace(entity.id, path); !added) {
                    problem(path, field, "cushion id is already used in " + it->second);
                }
                break;
            case world::EntityType::BossGate:
                check_gate(path, map, entity);  // 지키는 몬스터가 보스인지 (19b)
                break;
        }
    }
}

// 안개 문 (19b): 지키는 몬스터(맵 로더가 같은 맵에 있는지 이미 확인)의 파일에 "boss" 칸이 있어야 해요.
// 보스가 아니면 문을 깨워도 몬스터가 스스로 알아채 버리고, 쓰러뜨려도 깃발이 서지 않아요.
void ContentAudit::check_gate(const std::string& path, const world::MapData& map, const world::MapEntity& gate) {
    for (const auto& entity : map.entities) {
        if (entity.type != world::EntityType::Monster || entity.id != gate.guards) continue;
        const auto loaded = content::load_monster_file(root_, entity.data);
        if (loaded.ok() && !loaded.value->boss) {
            problem(path, "entities." + gate.id + ".guards", "guarded monster is not a boss: " + entity.data);
        }
        return;
    }
}

// 막히는 곳 찾기 (19d): 등장 자리마다 걸어서 닿는 칸을 퍼뜨려 보고,
// 출구·다른 등장 자리·물건(몬스터, 쿠션, 마을 사람…) 중 못 닿는 것이 있으면 알려요.
// 어느 등장 자리로 들어오든 맵 전체를 다닐 수 있어야 플레이어가 갇히지 않아요.
// 안개 문은 평소 열려 있으니 지나갈 수 있는 칸으로 셉니다(싸움 중에만 막혀요).
void ContentAudit::check_reach(const std::string& path, const world::MapData& map) {
    for (const auto& spawn : map.spawn_points) {
        if (!map.is_walkable(spawn.position)) continue;  // 벽 위 등장 자리는 맵 읽기에서 이미 알려요
        const auto reached = world::reachable_from(map, spawn.position);
        const std::string from = " from spawn point " + spawn.id;
        for (std::size_t i = 0; i < map.exits.size(); ++i) {
            const auto& exit = map.exits[i];
            if (!world::reaches_area(map, reached, exit.area_min, exit.area_max)) {
                problem(path, "exits[" + std::to_string(i) + "]", "exit cannot be reached" + from);
            }
        }
        for (const auto& other : map.spawn_points) {
            if (!world::reaches(map, reached, other.position)) {
                problem(path, "spawn_points." + other.id, "spawn point cannot be reached" + from);
            }
        }
        for (const auto& entity : map.entities) {
            if (!world::reaches(map, reached, entity.tile)) {
                problem(path, "entities." + entity.id, "entity cannot be reached" + from);
            }
        }
    }
}

// 출구: 갈 맵과 그 맵의 등장 자리가 있는지 (맵을 모두 읽은 뒤에)
void ContentAudit::check_exits() {
    for (const auto& [path, map] : maps_) {
        for (std::size_t i = 0; i < map.exits.size(); ++i) {
            const auto& exit = map.exits[i];
            const std::string field = "exits[" + std::to_string(i) + "]";
            const auto target = maps_.find(exit.to_map);
            if (target == maps_.end()) {
                problem(path, field + ".to_map", "missing or broken map: " + exit.to_map);
            } else if (!has_start(target->second, exit.to_spawn)) {
                problem(path, field + ".to_spawn", exit.to_map + " has no spawn point " + exit.to_spawn);
            }
        }
    }
}

// 이름 바꿈 표: 새 이름은 있어야 하고, 옛 이름은 더 이상 쓰이지 않아야 해요
void ContentAudit::check_aliases() {
    ++checked_;
    const auto loaded = save::load_save_aliases(root_);
    take(loaded.errors);
    if (!loaded.ok()) return;
    const std::string file(save::kSaveAliasesPath);
    const auto check = [&](const std::string& kind, const save::SaveAliases::Table& table, const auto& known) {
        for (const auto& [old_name, next] : table) {
            const std::string field = kind + "." + old_name;
            if (known(old_name)) problem(file, field, "old name is still in use");
            if (next && !known(*next)) problem(file, field, "unknown new name: " + *next);
        }
    };
    check("items", loaded.value->items, [this](const std::string& id) { return items_.find(id) != nullptr; });
    check("spells", loaded.value->spells, [this](const std::string& id) { return spells_.contains(id); });
    check("cushions", loaded.value->cushions, [this](const std::string& id) { return cushions_.contains(id); });
    check("quests", loaded.value->quests, [this](const std::string& id) { return quests_.contains(id); });
    check("maps", loaded.value->maps, [this](const std::string& path) { return maps_.contains(path); });
}

}  // namespace wind::tools
