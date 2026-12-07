#pragma once

// 이 파일은 무엇을 하나요?
// 타이틀의 슬롯 목록에 보여 줄 "슬롯 한 줄 요약"이에요. (명세 13.1, 17a)
// 본 저장과 자동 저장을 읽어 보고, 어떤 상태인지(비었음·있음·손상·새 버전)와
// 이름·레벨·맵·플레이 시간을 모아요. 파일을 고치지 않고 읽기만 해요.
// 콘텐츠(아이템·맵)와 맞는지는 여기서 보지 않아요. 진짜 불러올 때 SavePicker가 확인해요.

#include <array>
#include <cstdint>
#include <string>

namespace wind::save {
class SaveSlots;
}

namespace wind::game {

struct SlotSummary {
    enum class State : std::uint8_t {
        Empty,    // 저장이 없어요 (새 게임만)
        Ready,    // 불러올 수 있어요
        Damaged,  // 손상된 파일이 있어요 (이어하기를 고르면 백업 확인 창이 떠요)
        TooNew,   // 더 새로운 게임 버전의 저장 (불러오지도 덮어쓰지도 못해요)
    };
    int slot = 1;                    // 1~3
    State state = State::Empty;
    // 아래는 읽을 수 있는 저장이 있을 때만 채워져요 (본/자동 중 새것)
    std::string hero_name;
    int level = 0;
    std::string map;                 // 맵 파일 (화면에는 맵 이름으로 바꿔 보여 줘요)
    double play_time_seconds = 0.0;
    std::int64_t saved_at = 0;       // 유닉스 초 (가장 최근 슬롯 고르기)
    [[nodiscard]] bool has_save() const { return !hero_name.empty(); }
};

// 슬롯 하나를 요약해요
[[nodiscard]] SlotSummary summarize_slot(const save::SaveSlots& slots, int slot);

// 슬롯 1~3을 모두 요약해요
[[nodiscard]] std::array<SlotSummary, 3> summarize_slots(const save::SaveSlots& slots);

}  // namespace wind::game
