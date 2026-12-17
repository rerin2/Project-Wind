#pragma once

// 이 파일은 무엇을 하나요?
// 콘텐츠가 바뀐 뒤에도 옛 저장을 이어 할 수 있게, 확인(check_save_content) 전에 저장을 새 콘텐츠에 맞춰요.
// - 이름 바꿈 표대로 옛 이름 → 새 이름 (save::apply_aliases)
// - 한 칸 상한이 줄었으면: 넘친 만큼 빈 가방 칸으로, 자리가 없으면 주인공 발밑 바닥으로 (잃지 않아요).
//   바닥이 저장 상한(맵마다 512개)을 넘게 되면 손대지 않아요
// - 이제 쓸 수 없는 아이템이 든 단축 칸, 요구 지능이 올라 못 쓰는 마술 칸: 칸만 비워요 (아이템·배운 마술은 그대로)
// - 서 있던 자리가 벽이 됐거나 맵이 없어졌으면: 마지막 쿠션 → 그 맵의 기본 자리 → 시작 맵의 기본 자리
// - 룬 흔적이 벽 속에 묻혔으면: 룬을 지갑으로 돌려줘요
// 표에 없는 모르는 이름은 고치지 않아요. 그건 확인에서 손상으로 잡혀 플레이어에게 물어봐요(조용히 버리지 않기).
// 메모리 안에서만 고치고, 파일은 다음 저장 때 새 내용으로 써져요.

#include "game/save/save_content_check.hpp"

#include "wind/save/save_aliases.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace wind::game {

// start_map: 새 게임이 시작하는 맵 (갈 곳이 없을 때 마지막 선택). 고친 일은 notes에 한 줄씩 적어요.
void repair_save(save::SaveData& data, const SaveContent& content, const save::SaveAliases& aliases,
                 std::string_view start_map, std::vector<std::string>& notes);

}  // namespace wind::game
