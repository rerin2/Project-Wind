#pragma once

// 이 파일은 무엇을 하나요?
// 콘텐츠 이름이 바뀌었을 때 옛 저장을 이어 주는 "이름 바꿈 표"예요. (명세 12장, docs/SAVE_FORMAT.md 4절)
// 저장 파일에는 아이템·마술·쿠션·퀘스트 id와 맵 파일 이름이 적혀 있어요. 콘텐츠에서 그 이름을 바꾸거나 없애면
// 옛 저장이 모르는 이름을 가리키게 돼요. 이 표(content/save_aliases.json)가 "옛 이름 → 새 이름"을 알려 줘요.
// 새 이름 자리가 없으면(null) "일부러 없앤 것"이에요. 표에 없는 모르는 이름은 건드리지 않아요(손상으로 물어봐요).

#include "wind/save/save_data.hpp"

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace wind::save {

struct SaveAliases {
    // 옛 이름 → 새 이름 (없음 = 일부러 없앤 콘텐츠)
    using Table = std::map<std::string, std::optional<std::string>, std::less<>>;
    Table items;
    Table spells;
    Table cushions;
    Table quests;  // (18c)
    Table maps;  // 맵 파일 위치 (예: "maps/old.json")
};

// 저장 속 옛 이름을 모두 새 이름으로 바꿔요. 바꾼 일은 notes에 한 줄씩 적어요(로그용).
// 없앤 콘텐츠: 아이템·마술·쿠션·퀘스트는 저장에서 빼고, 없앤 맵의 바닥 아이템은 지우고, 룬 흔적은 지갑으로 돌려줘요.
// 주인공이 없앤 맵에 있었으면 position.map을 비워 둬요(빈 글자 = "새 자리를 정해 주세요").
void apply_aliases(SaveData& data, const SaveAliases& aliases, std::vector<std::string>& notes);

// 룬 흔적을 지우고 담긴 룬을 지갑에 돌려줘요 (지갑 상한까지). 닿을 수 없게 된 흔적에 써요.
void refund_trace(SaveData& data, std::vector<std::string>& notes);

}  // namespace wind::save
