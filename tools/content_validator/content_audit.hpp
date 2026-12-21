#pragma once

// 이 파일은 무엇을 하나요?
// 콘텐츠 폴더 전체를 한 번에 검사해요. (명세 14.4)
// 게임은 맵에 들어갈 때 필요한 파일만 읽고, 틀린 몬스터는 조용히 빼요. 그래서 오타를 늦게 알게 돼요.
// 이 검사는 모든 파일을 미리 읽고, 파일끼리 가리키는 곳이 진짜 있는지까지 봐요:
//   맵 → 타일 그림·몬스터·주민·출구·효과·날씨·음악·발소리 / 몬스터 → 그림 칸·효과·드롭 아이템
//   아이템 → 무기 파일·아이콘 칸 / 주민 → 그림·얼굴·대화·상점 / 상점 → 아이템·마술 / 퀘스트 → 몬스터·아이템·주민·맵·대화 / 소리 목록 → WAV / 이름 바꿈 표 → 새 이름
// 읽기만 하고 아무것도 고치지 않아요.

#include "engine/audio/sound_catalog.hpp"

#include "wind/combat/sprite_strip.hpp"
#include "wind/content/error_list.hpp"
#include "wind/items/item_catalog.hpp"
#include "wind/world/map.hpp"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace wind::tools {

class ContentAudit {
public:
    explicit ContentAudit(std::filesystem::path content_root);

    // 모두 검사하고 틀린 곳을 돌려줘요 (비어 있으면 모두 맞아요). 한 번만 불러요.
    [[nodiscard]] std::vector<content::ContentError> run();
    // 확인한 파일 수 (0에 가까우면 폴더 위치가 틀린 거예요)
    [[nodiscard]] std::size_t checked_files() const { return checked_; }

private:
    void check_sounds();
    void check_items();
    void check_spells();
    void check_attacks();
    void check_monsters();
    void check_npcs();
    void check_dialogues();
    void check_shops();
    void check_quests();
    void check_effects();
    void check_maps();
    void check_tiles(const world::MapData& map, const world::Tileset& tileset);
    void check_ambience(const std::string& path, const world::Ambience& ambience);
    void check_entities(const std::string& path, const world::MapData& map);
    // 안개 문이 지키는 몬스터가 보스인지 (19b)
    void check_gate(const std::string& path, const world::MapData& map, const world::MapEntity& gate);
    // 모든 등장 자리에서 출구·다른 등장 자리·물건까지 걸어서 갈 수 있나요? (19d)
    void check_reach(const std::string& path, const world::MapData& map);
    void check_exits();
    void check_aliases();

    // 폴더 안의 .json마다 한 번씩 (콘텐츠 폴더 기준 위치로, 이름 순서대로)
    void each_json(std::string_view folder, const std::function<void(const std::string&)>& check);
    void take(const std::vector<content::ContentError>& errors);  // 읽기 오류를 그대로 모아요
    void problem(const std::string& file, std::string field, std::string message);
    // 그림이 있고, 적어도 이만한 크기인가요?
    void need_image(const std::string& file, const std::string& field, const std::string& image, std::int64_t width,
                    std::int64_t height);
    // 그림 띠에 칸이 이만큼 있나요?
    void need_strip(const std::string& file, const combat::SpriteStrip& strip, int frames);
    void need_sound(const std::string& file, const std::string& field, const std::string& id);
    void need_effect(const std::string& file, const std::string& field, const std::string& effect);
    [[nodiscard]] bool exists(const std::string& path) const;

    std::filesystem::path root_;
    std::vector<content::ContentError> problems_;
    std::size_t checked_ = 0;
    engine::SoundCatalog sounds_;
    items::ItemCatalog items_;
    std::set<std::string> spells_;                 // 있는 마술 id
    std::set<std::string> shop_talks_;             // 상점을 여는 마디가 있는 대화 파일 (18b)
    std::set<std::string> monsters_;               // 있는 몬스터 id (18c)
    std::set<std::string> npcs_;                   // 있는 주민 id (18c)
    std::set<std::string> quests_;                 // 있는 퀘스트 id (18c)
    std::map<std::string, std::string> quest_talks_;  // 대화가 말하는 퀘스트 → 그 대화 파일 (18c)
    std::set<std::string> accepted_;               // 어떤 대화가 주는 퀘스트 (18c)
    std::set<std::string> claimed_;                // 어떤 대화가 보상을 주는 퀘스트 (18c)
    std::set<std::string> effects_;                // 읽힌 효과 파일
    std::map<std::string, world::MapData> maps_;   // 읽힌 맵 (파일 위치 → 맵)
    std::map<std::string, std::string> cushions_;  // 쿠션 id → 맵 파일 (게임 전체에서 하나뿐이어야 해요)
};

}  // namespace wind::tools
