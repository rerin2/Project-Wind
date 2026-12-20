#pragma once

// 이 파일은 무엇을 하나요?
// 보스 처치 기록이에요. (19b, 명세 9.5 "보스는 다시 나타나지 않는다", 개발자와 정함: 룬 + 혜성 광선)
// - 박자마다 이번에 쓰러진 몬스터를 보고, 보스면:
//   1) 월드 깃발 "boss:<맵 id>/<보스 id>"를 세워요 (저장되어 다시 나타나지 않아요)
//   2) 보스 데이터의 teaches_spell 마술을 배우고, 빈 마술 칸이 있고 지능이 되면 칸에도 넣어요
//   룬(rune_reward)은 다른 몬스터처럼 FieldRunes가 줘요.
// - 맵을 읽을 때 이미 쓰러뜨린 보스를 몬스터 목록에서 빼요 (remove_defeated).
// 게임 규칙이라 SDL을 몰라요. 배너·저장은 앱이 돌려받은 BossDefeat를 보고 해요.

#include <cstddef>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace wind::game {

class FieldCombat;
class HeroProgress;
class Monster;
class SpellShelf;
class WorldFlags;

// 보스 하나를 쓰러뜨린 일 (앱이 배너를 띄우고 저장해요)
struct BossDefeat {
    std::string boss_name;    // 보여 줄 이름 ("수정 여왕 갑옷벌레")
    std::string spell_name;   // 새로 배운 마술 이름 (없거나 이미 배웠으면 비어요)
};

class BossRecord {
public:
    // 모두 필드 밖(FieldPlay)에 있는 것들을 빌려요. content_root: 마술 파일을 읽을 곳
    BossRecord(WorldFlags& flags, HeroProgress& progress, SpellShelf& spells, std::filesystem::path content_root);

    // 한 박자: 이번 박자에 쓰러진 보스마다 깃발·마술. map_id: 지금 맵의 id (깃발 이름에 써요)
    std::vector<BossDefeat> step(const FieldCombat& combat, std::string_view map_id);

    // 이미 쓰러뜨린 보스를 몬스터 목록에서 빼요. 뺀 수를 돌려줘요.
    static std::size_t remove_defeated(std::vector<Monster>& monsters, std::string_view map_id,
                                       const WorldFlags& flags);

private:
    // 마술을 배워요. 새로 배웠으면 마술 이름, 아니면(없음·못 읽음·이미 배움) 빈 글자
    std::string teach(const std::string& spell_id);

    WorldFlags& flags_;
    HeroProgress& progress_;
    SpellShelf& spells_;
    std::filesystem::path content_root_;
};

}  // namespace wind::game
