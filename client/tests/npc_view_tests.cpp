// 이 파일은 무엇을 하나요?
// 마을 사람 연출(NpcView, 18a)을 숙제 검사해요.
// - 시간이 지나면 숨 쉬고 눈을 깜빡여요. 사람마다 박자가 달라요
// - 가까운 사람 위에 말풍선이 나타나고, 멀어지면 사라져요
// - 퀘스트 표시(18d)는 톡 나타나고, 말풍선이 뜨면 자리를 비켜요
#include "game/presentation/npc_view.hpp"

#include <gtest/gtest.h>

#include <set>

using wind::game::Npc;
using wind::game::NpcView;

namespace {

constexpr float kDt = 1.0f / 60.0f;

std::vector<Npc> two_people() {
    return {Npc{"a", {}, {}, {100.0f, 200.0f}}, Npc{"b", {}, {}, {200.0f, 200.0f}}};
}

std::size_t queued(const NpcView& view) {
    wind::engine::Camera2D camera;
    wind::engine::RenderQueue queue;
    view.queue(camera, queue);
    return queue.commands().size();
}

}  // namespace

TEST(NpcView, BreathesAndBlinks) {
    const auto people = two_people();
    NpcView view(people, {}, {}, {}, {});
    std::set<int> frames;
    bool different = false;
    for (int i = 0; i < 600; ++i) {  // 10초
        view.update(kDt, std::nullopt);
        frames.insert(view.frame_of(0));
        different = different || view.frame_of(0) != view.frame_of(1);
    }
    EXPECT_EQ(frames, (std::set<int>{0, 1, 2}));
    EXPECT_TRUE(different);  // 둘이 똑같이 움직이지 않아요
}

TEST(NpcView, BubbleShowsOnlyWhenNear) {
    const auto people = two_people();
    NpcView view(people, {}, {}, {}, {});
    view.update(kDt, std::nullopt);
    const std::size_t without = queued(view);
    for (int i = 0; i < 30; ++i) view.update(kDt, 0u);
    EXPECT_FLOAT_EQ(view.bubble_amount(), 1.0f);
    EXPECT_EQ(queued(view), without + 1);  // 말풍선 하나가 늘어요
    view.update(kDt, 1u);
    EXPECT_LT(view.bubble_amount(), 0.5f);  // 다른 사람에게 가면 처음부터 다시 톡
    for (int i = 0; i < 30; ++i) view.update(kDt, std::nullopt);
    EXPECT_EQ(queued(view), without);
}

TEST(NpcView, QuestMarkPopsInAndGivesWayToTheBubble) {
    using wind::game::QuestMark;
    const auto people = two_people();
    NpcView view(people, {}, {}, {}, {});
    view.update(kDt, std::nullopt);
    const std::size_t without = queued(view);
    view.set_marks({QuestMark::Offer});  // 두 번째 사람은 표시 없음
    EXPECT_FLOAT_EQ(view.mark_amount(0), 0.0f);
    for (int i = 0; i < 30; ++i) view.update(kDt, std::nullopt);
    EXPECT_FLOAT_EQ(view.mark_amount(0), 1.0f);
    EXPECT_FLOAT_EQ(view.mark_amount(1), 0.0f);
    EXPECT_EQ(queued(view), without + 1);
    view.set_marks({QuestMark::Offer});  // 같은 표시면 다시 시작하지 않아요
    EXPECT_FLOAT_EQ(view.mark_amount(0), 1.0f);
    view.set_marks({QuestMark::Reward});  // 바뀌면 처음부터 톡
    EXPECT_FLOAT_EQ(view.mark_amount(0), 0.0f);
    for (int i = 0; i < 30; ++i) view.update(kDt, 0u);
    EXPECT_FLOAT_EQ(view.mark_amount(0), 0.0f);  // 말풍선만 보여요
    EXPECT_EQ(queued(view), without + 1);
    for (int i = 0; i < 30; ++i) view.update(kDt, std::nullopt);
    EXPECT_FLOAT_EQ(view.mark_amount(0), 1.0f);  // 멀어지면 다시 보여요
}
