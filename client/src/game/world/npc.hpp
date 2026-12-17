#pragma once

// 이 파일은 무엇을 하나요?
// 맵에 서 있는 마을 사람(NPC) 한 명이에요. (명세 11.1, 18a)
// 맵의 "npc" 물건 + NPC 설명 파일 + 대화 파일(+ 상점 주인이면 상점 파일, 18b)을 읽어 하나로 묶어요. 움직이지 않는 값이라 SDL을 몰라요.

#include "engine/core/math.hpp"

#include "wind/shop/shop_data.hpp"
#include "wind/story/dialogue.hpp"
#include "wind/story/npc_data.hpp"
#include "wind/world/map.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace wind::game {

struct Npc {
    std::string id;            // 맵에서의 이름 (예: "village_moka")
    story::NpcData data;       // 누구인가: 이름, 그림, 얼굴
    story::Dialogue dialogue;  // 할 말
    engine::Vec2 feet;         // 서 있는 발 위치 (픽셀)
    std::optional<shop::ShopData> shop = {};  // 상점 주인이면 그 상점 (18b)
};

// 맵의 NPC 자리마다 설명·대화·상점 파일을 읽어 NPC를 만들어요.
// 파일이 잘못된 NPC는 이유를 기록하고 그 사람만 빼요 (맵은 열려요: 마을이 안 열리면 게임을 못 시작하니까요).
[[nodiscard]] std::vector<Npc> load_npcs(const std::filesystem::path& content_root, const world::MapData& map);

}  // namespace wind::game
