// 이 파일은 무엇을 하나요?
// 아이템·마술 설명 글 만들기 (item_text.hpp 설명 참고).

#include "app/item_text.hpp"

#include <cmath>
#include <format>
#include <string_view>

namespace wind::client {
namespace {

// 마술 동작 이름
std::string_view motion_name(combat::SpellMotion motion) {
    switch (motion) {
        case combat::SpellMotion::Projectile: return "빛 탄";
        case combat::SpellMotion::Melee: return "근접";
        case combat::SpellMotion::Beam: return "광선 (누르는 동안)";
    }
    return {};
}

}  // namespace

std::string item_kind_text(const items::ItemDef& def) {
    switch (def.kind) {
        case items::ItemKind::Consumable: {
            std::string text = "소비";
            if (def.use && def.use->heal_hp > 0) text += std::format(" · HP +{}", def.use->heal_hp);
            if (def.use && def.use->heal_mp > 0) text += std::format(" · MP +{}", def.use->heal_mp);
            return text;
        }
        case items::ItemKind::Material: return "재료";
        case items::ItemKind::Weapon: return "무기";
    }
    return {};
}

std::string weapon_text(const combat::Weapon& weapon, float carry_weight, bool heavy) {
    if (!heavy) return std::format("무기 · 무게 {:g}", weapon.weight);
    return std::format("무기 · 무게 {:g} / {:g} · 무거움", weapon.weight, std::floor(carry_weight));
}

std::string spell_need_text(const combat::Spell& spell, int intelligence) {
    return std::format("요구 지능 {} (지금 {})", spell.intelligence_required, intelligence);
}

std::string spell_cost_text(const combat::Spell& spell) {
    const std::string mp = spell.mp_per_second > 0.0f ? std::format("MP 초당 {:g}", spell.mp_per_second)
                                                       : std::format("MP {}", spell.mp_cost);
    return std::format("{} · 시전 {:g}초", mp, spell.cast_seconds);
}

std::string spell_power_text(const combat::Spell& spell) {
    const bool beam = spell.motion == combat::SpellMotion::Beam;
    return std::format("위력 {}{:g} · {}", beam ? "초당 " : "", spell.power, motion_name(spell.motion));
}

}  // namespace wind::client
