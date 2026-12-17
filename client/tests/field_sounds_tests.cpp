// 이 파일은 무엇을 하나요?
// 필드 일 → 소리 id(FieldSounds)를 시험해요. (17d)
// - 공격·마술 데이터의 소리 id, 없으면 조용
// - 맞힘 소리 + 치명타 반짝 소리
// - 발소리: 걸음마다, 멈추면 다시 반 걸음부터, 발밑에 소리가 없으면 조용
// - 꺼내면 비고, 너무 많이 쌓이지 않아요
// - 저장소 데이터(공격·마술·타일·맵)에 적은 소리 id가 모두 소리 목록에 있어요
#include "game/presentation/field_sounds.hpp"

#include "engine/audio/sound_catalog_loader.hpp"
#include "game/combat/hit_resolution.hpp"

#include "wind/combat/attack.hpp"
#include "wind/combat/spell.hpp"
#include "wind/content/attack_loader.hpp"
#include "wind/content/map_loader.hpp"
#include "wind/content/spell_loader.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <string>
#include <vector>

namespace {

using wind::game::FieldSounds;
using Ids = std::vector<std::string>;

TEST(FieldSounds, UsesDataSoundIds) {
    FieldSounds sounds;
    wind::combat::AttackData attack;
    attack.sfx = "swing_light";
    wind::combat::Spell spell;
    spell.sfx = "spell_star";
    sounds.add_swing(&attack);
    sounds.add_cast(&spell);
    sounds.add_swing(nullptr);                     // 공격이 없으면 조용
    sounds.add_cast(nullptr);
    const wind::combat::AttackData quiet;           // 소리 id가 없으면 조용
    sounds.add_swing(&quiet);
    EXPECT_EQ(sounds.take(), (Ids{"swing_light", "spell_star"}));
    EXPECT_TRUE(sounds.take().empty());  // 꺼내면 비어요
}

TEST(FieldSounds, CriticalHitAddsSparkle) {
    FieldSounds sounds;
    wind::game::HitEvent hit;
    hit.sound = "hit";
    sounds.add_hit(hit);
    hit.critical = true;
    sounds.add_hit(hit);
    hit.sound.clear();  // 맞힘 소리가 없어도 치명타 반짝은 나요
    sounds.add_hit(hit);
    EXPECT_EQ(sounds.take(), (Ids{"hit", "hit", std::string(wind::game::kCriticalSound),
                                  std::string(wind::game::kCriticalSound)}));
}

TEST(FieldSounds, FootstepsFollowDistance) {
    FieldSounds sounds;
    sounds.walk(10.0f, true, "step_grass");  // 반 걸음(18)에 못 미침
    EXPECT_TRUE(sounds.take().empty());
    sounds.walk(10.0f, true, "step_grass");  // 20: 첫 걸음
    EXPECT_EQ(sounds.take(), (Ids{"step_grass"}));
    sounds.walk(36.0f, true, "");            // 발밑에 소리가 없으면 걸음은 세도 조용
    EXPECT_TRUE(sounds.take().empty());
    sounds.walk(0.0f, false, "step_dirt");   // 멈춤: 다시 반 걸음부터
    sounds.walk(18.0f, true, "step_dirt");
    EXPECT_EQ(sounds.take(), (Ids{"step_dirt"}));
}

TEST(FieldSounds, IgnoresEmptyAndCapsPending) {
    FieldSounds sounds;
    sounds.add("");
    EXPECT_TRUE(sounds.take().empty());
    for (int i = 0; i < 200; ++i) sounds.add("hit");
    EXPECT_EQ(sounds.take().size(), 64u);
}

// 저장소 데이터의 소리 id가 모두 목록에 있어요 (오타면 게임에서 조용해지니까 여기서 잡아요)
TEST(FieldSounds, RepositorySoundIdsExistInCatalog) {
    const std::filesystem::path root(WIND_TEST_CONTENT_DIR);
    const auto catalog = wind::engine::load_sound_catalog_file(root, "audio/sounds.json");
    ASSERT_TRUE(catalog.ok());
    const auto expect_sound = [&](const std::string& id, const std::string& where) {
        EXPECT_TRUE(catalog.value->find_sound(id)) << id << " in " << where;
    };
    for (const auto id : {wind::game::kDodgeSound, wind::game::kHeroHurtSound, wind::game::kCriticalSound,
                          wind::game::kVanishSound}) {
        expect_sound(std::string(id), "field_sounds.hpp");
    }
    int with_sound = 0;  // 소리가 적힌 공격·마술 수 (하나도 없으면 시험이 헛돌아요)
    for (const auto& entry : std::filesystem::directory_iterator(root / "attacks")) {
        const std::string path = "attacks/" + entry.path().filename().string();
        const auto attack = wind::content::load_attack_file(root, path);
        ASSERT_TRUE(attack.ok()) << path;
        if (attack.value->sfx) {
            expect_sound(*attack.value->sfx, path);
            ++with_sound;
        }
        if (attack.value->hit_sfx) expect_sound(*attack.value->hit_sfx, path);
    }
    for (const auto& entry : std::filesystem::directory_iterator(root / "spells")) {
        const std::string path = "spells/" + entry.path().filename().string();
        const auto spell = wind::content::load_spell_file(root, path);
        ASSERT_TRUE(spell.ok()) << path;
        if (spell.value->sfx) {
            expect_sound(*spell.value->sfx, path);
            ++with_sound;
        }
        if (spell.value->hit_sfx) expect_sound(*spell.value->hit_sfx, path);
    }
    EXPECT_GT(with_sound, 0);
    for (const char* path : {"maps/test_meadow.json", "maps/test_forest.json", "maps/test_cave.json", "maps/village.json"}) {
        const auto map = wind::content::load_map_file(root, path);
        ASSERT_TRUE(map.ok()) << path;
        EXPECT_TRUE(catalog.value->find_music(map.value->map.ambience.music)) << path;  // 맵마다 음악이 있어요
        for (const auto& tile : map.value->tileset.tiles) {
            if (!tile.footstep.empty()) expect_sound(tile.footstep, tile.name);
        }
    }
}

}  // namespace
