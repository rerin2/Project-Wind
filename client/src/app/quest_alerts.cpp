// 이 파일은 무엇을 하나요?
// 퀘스트 알림: 일어난 일 → 배너 글과 알림 줄.

#include "app/quest_alerts.hpp"

#include "app/field_ui.hpp"
#include "app/item_hud.hpp"
#include "engine/audio/sdl_audio.hpp"
#include "game/quests/quest_keeper.hpp"

#include <format>

namespace wind::client {
namespace {

constexpr std::string_view kQuestSound = "ui_quest";  // 다 이룸·보상 받음

}  // namespace

void QuestAlerts::update(bool hud_visible, FieldUi& ui, ItemHud& items) {
    if (!hud_visible) return;  // 일은 공책에 모여 있으니 나중에 꺼내요
    for (const auto& event : quests_.take_events()) show(event, items);
    if (banners_.empty() || ui.banner_visible()) return;
    ui.announce(banners_.front());
    banners_.pop_front();
}

void QuestAlerts::show(const quest::QuestEvent& event, ItemHud& items) {
    const auto* quest = quests_.catalog().find(event.quest);
    if (quest == nullptr) return;
    switch (event.kind) {
        case quest::QuestEvent::Kind::Accepted: banners_.push_back("퀘스트를 받았다 — " + quest->name); break;
        case quest::QuestEvent::Kind::Progress: {
            const auto& target = quest->targets[event.target];
            // 한 번이면 되는 목표(대화·방문)는 숫자 없이
            items.note(quest->id + target.id, target.count == 1 ? target.label + " 완료"
                                                                : std::format("{} {}/{}", target.label, event.count, target.count));
            break;
        }
        case quest::QuestEvent::Kind::Completed:
            banners_.push_back("퀘스트를 이뤘다 — " + quest->name);
            audio_.play(kQuestSound);
            break;
        case quest::QuestEvent::Kind::Claimed:
            banners_.push_back(std::format("보상을 받았다 — 룬 {}", quest->reward.runes));
            for (const auto& item : quest->reward.items) items.received(item);
            audio_.play(kQuestSound);
            break;
    }
}

}  // namespace wind::client
