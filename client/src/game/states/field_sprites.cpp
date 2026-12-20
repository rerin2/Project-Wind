// 이 파일은 무엇을 하나요?
// 필드 화면의 그림 파일 읽기. 같은 파일은 리소스 관리자가 한 번만 읽어요.

#include "game/states/field_sprites.hpp"

#include "engine/resources/resource_manager.hpp"
#include "game/presentation/cushion_view.hpp"
#include "game/presentation/loot_view.hpp"
#include "game/presentation/npc_view.hpp"
#include "game/states/field_assets.hpp"

#include <string_view>

namespace wind::game {
namespace {

// 휘두를 때 보이는 칼자국 그림 (흰 반달, 생성기 스크립트가 그려요)
constexpr std::string_view kSlashTexture = "fx/slash_arc.bmp";

}  // namespace

FieldSprites load_field_sprites(engine::ResourceManager& resources, const FieldAssets& assets) {
    FieldSprites sprites;
    sprites.slash = resources.texture(kSlashTexture);
    sprites.cushion = resources.texture(kCushionTexture);
    sprites.item_icons = resources.texture(kItemIconsTexture);
    sprites.talk_bubble = resources.texture(kTalkBubbleTexture);
    sprites.quest_marks = resources.texture(kQuestMarksTexture);
    for (const auto& dummy : assets.dummies) sprites.dummies.push_back(resources.texture(dummy.data().sprite.image));
    for (const auto& monster : assets.monsters) sprites.monsters.push_back(resources.texture(monster.data().sprite.image));
    for (const auto& npc : assets.npcs) sprites.npcs.push_back(resources.texture(npc.data.sprite.image));
    return sprites;
}

}  // namespace wind::game
