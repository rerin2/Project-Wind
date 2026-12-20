#pragma once

// 이 파일은 무엇을 하나요?
// 마을 사람 보여 주기예요. (명세 11.1, 18a) 게임 결과는 바꾸지 않아요.
// - 서 있는 그림과 그림자, 천천히 숨 쉬기, 가끔 눈 깜빡임 (사람마다 박자가 달라요)
// - 말을 걸 수 있을 만큼 가까운 사람 머리 위에 말풍선이 톡 나타나 둥실거려요
// - 퀘스트 표시(18d): 줄 퀘스트가 있으면 "!", 줄 보상이 있으면 "?"가 머리 위에 떠요. 말풍선이 뜨면 자리를 비켜요
// 대화 중 게임 시간이 멈춰도 화면 시계로 움직여서, 이야기하는 동안에도 살아 있어 보여요.

#include "engine/camera/camera2d.hpp"
#include "engine/render/render_queue.hpp"
#include "game/quests/quest_mark.hpp"
#include "game/world/npc.hpp"

#include <cstddef>
#include <optional>
#include <string_view>
#include <vector>

namespace wind::game {

// 말풍선 그림 위치 (콘텐츠 폴더 기준)
inline constexpr std::string_view kTalkBubbleTexture = "npcs/talk_bubble.bmp";
// 퀘스트 표시 그림: 16x16 두 칸, "!"와 "?" (18d)
inline constexpr std::string_view kQuestMarksTexture = "npcs/quest_marks.bmp";

class NpcView {
public:
    // npcs: 맵의 사람들 (이 물건보다 오래 살아 있어야 해요), sprites: 같은 순서의 그림,
    // shadow: 발밑 그림자, bubble: 말풍선, marks: 퀘스트 표시
    NpcView(const std::vector<Npc>& npcs, std::vector<engine::TextureHandle> sprites, engine::TextureHandle shadow,
            engine::TextureHandle bubble, engine::TextureHandle marks);

    // 사람마다의 퀘스트 표시 (npcs와 같은 순서, 모자라면 표시 없음). 바뀐 표시는 톡 나타나요
    void set_marks(const std::vector<QuestMark>& marks);
    // 화면 한 장마다. near: 말을 걸 수 있는 사람 번호 (없으면 말풍선이 사라져요)
    void update(float dt_seconds, std::optional<std::size_t> near);
    void queue(const engine::Camera2D& camera, engine::RenderQueue& queue) const;

    // 지금 보여 줄 그림 칸: 0 보통, 1 숨 쉬기, 2 눈 깜빡임 (테스트용으로도 써요)
    [[nodiscard]] int frame_of(std::size_t index) const;
    // 말풍선이 나타난 정도 0~1
    [[nodiscard]] float bubble_amount() const { return bubble_amount_; }
    // 이 사람의 퀘스트 표시가 나타난 정도 0~1 (말풍선이 떠 있는 만큼 작아져요)
    [[nodiscard]] float mark_amount(std::size_t index) const;

private:
    // 한 사람의 퀘스트 표시
    struct MarkPop {
        QuestMark mark = QuestMark::None;
        float amount = 0.0f;  // 나타난 정도 0~1
    };
    // 머리 위에 떠서 둥실거리는 16x16 그림 하나 (말풍선과 퀘스트 표시)
    void queue_floating(const engine::Camera2D& camera, const Npc& npc, engine::TextureHandle texture, int frame,
                        float amount, engine::RenderQueue& queue) const;

    const std::vector<Npc>* npcs_;
    std::vector<engine::TextureHandle> sprites_;
    engine::TextureHandle shadow_;
    engine::TextureHandle bubble_;
    engine::TextureHandle marks_texture_;
    std::vector<MarkPop> marks_;              // npcs와 같은 순서 (18d)
    float clock_ = 0.0f;                      // 화면 시계 (초)
    std::optional<std::size_t> bubble_over_;  // 말풍선이 떠 있는(사라지는 중인) 사람
    float bubble_amount_ = 0.0f;
};

}  // namespace wind::game
