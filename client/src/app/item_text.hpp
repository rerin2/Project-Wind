#pragma once

// 이 파일은 무엇을 하나요?
// 아이템과 마술을 한 줄로 설명하는 글 모음이에요 (한 주제의 자유 함수, 18b).
// 가방 탭·마술 탭·상점이 같은 글을 써서, 어디서 봐도 같은 말로 보여요.

#include "wind/combat/spell.hpp"
#include "wind/combat/weapon.hpp"
#include "wind/items/item_def.hpp"

#include <string>

namespace wind::client {

// 종류와 효과: "소비 · HP +50", "재료", "무기"
[[nodiscard]] std::string item_kind_text(const items::ItemDef& def);
// 무기: "무기 · 무게 6", 들 수 있는 무게보다 무거우면 "무기 · 무게 14 / 8 · 무거움" (15a)
[[nodiscard]] std::string weapon_text(const combat::Weapon& weapon, float carry_weight, bool heavy);
// 마술: "요구 지능 14 (지금 10)"
[[nodiscard]] std::string spell_need_text(const combat::Spell& spell, int intelligence);
// 마술: "MP 10 · 시전 0.15초"
[[nodiscard]] std::string spell_cost_text(const combat::Spell& spell);
// 마술: "위력 1.4 · 근접"
[[nodiscard]] std::string spell_power_text(const combat::Spell& spell);

}  // namespace wind::client
