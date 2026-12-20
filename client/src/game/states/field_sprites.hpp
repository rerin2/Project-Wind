#pragma once

// 이 파일은 무엇을 하나요?
// 필드 화면이 쓰는 그림 번호표 묶음이에요. (18d에서 FieldState에서 떼어 냈어요)
// 파일에서 읽는 그림만 있어요. 리소스 관리자가 정리하니 지우지 않아도 돼요.
// (코드로 만드는 그림자·파티클·빛 그림은 FieldTextures에 있어요)

#include "engine/render/render_types.hpp"

#include <vector>

namespace wind::engine {
class ResourceManager;
}

namespace wind::game {

struct FieldAssets;

struct FieldSprites {
    engine::TextureHandle slash;                  // 칼자국 반달
    std::vector<engine::TextureHandle> dummies;   // 허수아비마다 그림 (assets.dummies와 같은 순서)
    std::vector<engine::TextureHandle> monsters;  // 몬스터마다 그림 (assets.monsters와 같은 순서, 11a)
    engine::TextureHandle cushion;                // 캣닢 쿠션 그림 판 (13b)
    engine::TextureHandle item_icons;             // 아이템 아이콘 그림 판 (14b)
    std::vector<engine::TextureHandle> npcs;      // 마을 사람마다 그림 (assets.npcs와 같은 순서, 18a)
    engine::TextureHandle talk_bubble;            // 말풍선 (18a)
    engine::TextureHandle quest_marks;            // 머리 위 "!"와 "?" (18d)
};

// 준비물에 적힌 그림들을 읽어요. 없는 파일은 체크무늬로 대신하고 리소스 관리자가 기록해요.
[[nodiscard]] FieldSprites load_field_sprites(engine::ResourceManager& resources, const FieldAssets& assets);

}  // namespace wind::game
