// 이 파일은 무엇을 하나요?
// 슬롯 요약 만들기: 본·자동 파일을 읽어 상태를 정하고, 읽을 수 있는 것 중 새것의 정보를 옮겨요.

#include "game/save/slot_summary.hpp"

#include "wind/progression/stats.hpp"
#include "wind/save/save_slots.hpp"

namespace wind::game {

SlotSummary summarize_slot(const save::SaveSlots& slots, int slot) {
    SlotSummary summary;
    summary.slot = slot;
    const save::SlotRead reads[] = {slots.read(slot, save::SaveKind::Main), slots.read(slot, save::SaveKind::Auto)};
    bool too_new = false;
    bool damaged = false;
    const save::SaveData* newest = nullptr;  // 읽은 것 중 새것 (같으면 본 저장, SavePicker와 같은 규칙)
    for (const auto& read : reads) {
        too_new = too_new || read.status == save::SaveStatus::TooNew;
        damaged = damaged || read.status == save::SaveStatus::Corrupt;
        if (read.status == save::SaveStatus::Ok && (newest == nullptr || read.data->saved_at > newest->saved_at)) {
            newest = &*read.data;
        }
    }
    // 상태: 새 버전이 가장 먼저(덮어쓰면 안 돼요), 그다음 손상(확인 창이 필요), 그다음 저장 있음
    if (too_new) {
        summary.state = SlotSummary::State::TooNew;
    } else if (damaged) {
        summary.state = SlotSummary::State::Damaged;
    } else if (newest != nullptr) {
        summary.state = SlotSummary::State::Ready;
    }
    if (newest != nullptr) {  // 손상이어도 읽히는 다른 파일이 있으면 그 정보를 보여 줘요
        summary.hero_name = newest->hero_name;
        summary.level = progression::level_of(newest->stats);
        summary.map = newest->position.map;
        summary.play_time_seconds = newest->play_time_seconds;
        summary.saved_at = newest->saved_at;
    }
    return summary;
}

std::array<SlotSummary, 3> summarize_slots(const save::SaveSlots& slots) {
    static_assert(save::SaveSlots::kSlotCount == 3, "slot list shows three rows");
    return {summarize_slot(slots, 1), summarize_slot(slots, 2), summarize_slot(slots, 3)};
}

}  // namespace wind::game
