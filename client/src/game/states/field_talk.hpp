#pragma once

// 이 파일은 무엇을 하나요?
// 필드의 "말 걸기" 담당이에요. (명세 11.1, 18a)
// - 맵의 마을 사람들을 가지고 있고, 주인공과 가장 가까운 사람을 찾아요.
// - E를 누르면(press_interact) 다음 박자에 주인공이 멈춰 그 사람을 바라보고(in_dialogue 상태),
//   "대화 시작" 요청을 남겨요. 앱이 요청을 꺼내 대화창을 열고, 대화가 끝나면 PlayerMotion::end_talk를 불러요.
// 게임 규칙이라 SDL을 몰라요.

#include "game/world/npc.hpp"

#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace wind::game {

class PlayerMotion;

// 말을 걸 수 있는 거리 (발에서 발까지, 픽셀). 위아래로 서면 그림이 닿아 보이는 거리가 약 47픽셀이라 그보다 조금 넉넉하게
inline constexpr float kTalkRange = 52.0f;

class FieldTalk {
public:
    explicit FieldTalk(std::vector<Npc> npcs) : npcs_(std::move(npcs)) {}

    // E를 눌렀어요 (화면 한 장마다, 박자 전에). 다음 박자에 처리해요.
    void press_interact() { interact_ = true; }
    // 한 박자 (주인공 계산 뒤에 불러요)
    void step(PlayerMotion& player);
    // 지금 말을 걸 수 있는 가장 가까운 사람의 번호. 멀거나, 쓰러졌거나, 쉬거나, 이미 대화 중이면 없음
    [[nodiscard]] std::optional<std::size_t> nearest(const PlayerMotion& player) const;
    // 대화 시작 요청을 꺼내요 (한 번만). 없으면 nullptr
    [[nodiscard]] const Npc* take_request();
    [[nodiscard]] const std::vector<Npc>& npcs() const { return npcs_; }

private:
    std::vector<Npc> npcs_;
    bool interact_ = false;               // 이번 박자에 처리할 E
    std::optional<std::size_t> request_;  // 앱이 꺼내 갈 대화 상대
};

}  // namespace wind::game
