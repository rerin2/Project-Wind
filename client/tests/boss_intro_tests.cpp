// 이 파일은 무엇을 하나요?
// 보스 등장 장면 시간표(BossIntro)를 숙제 검사(테스트)해요. (19c)
// - 처음엔 꺼져 있고, 시작하면 띠·이동·줌·포효·자막이 차례로, 끝나면 모두 제자리
// - 포효 신호는 한 번만
// - 건너뛰면 돌아오는 부분으로 넘어가고 포효하지 않아요
#include "game/presentation/boss_intro.hpp"

#include <gtest/gtest.h>

namespace {

using wind::game::BossIntro;

// dt씩 seconds만큼 흘려요 (포효 신호 수를 세요)
int run(BossIntro& intro, float seconds, float dt = 1.0f / 60.0f) {
    int roars = 0;
    for (float t = 0.0f; t < seconds; t += dt) {
        intro.update(dt);
        if (intro.take_roar()) ++roars;
    }
    return roars;
}

TEST(BossIntro, IdleUntilStarted) {
    BossIntro intro;
    intro.update(1.0f);
    EXPECT_FALSE(intro.playing());
    EXPECT_FLOAT_EQ(intro.zoom(), 1.0f);
    EXPECT_FLOAT_EQ(intro.letterbox(), 0.0f);
    EXPECT_FALSE(intro.take_roar());
}

TEST(BossIntro, PlaysInOrderAndEndsAtRest) {
    BossIntro intro;
    intro.start();
    EXPECT_TRUE(intro.playing());
    run(intro, 0.5f);
    EXPECT_FLOAT_EQ(intro.letterbox(), 1.0f);  // 띠가 다 들어왔어요
    EXPECT_GT(intro.focus(), 0.0f);            // 보스 쪽으로 가는 중
    EXPECT_FLOAT_EQ(intro.zoom(), 1.0f);       // 아직 줌 전
    EXPECT_EQ(run(intro, 1.2f), 1);            // 1.7초: 포효 한 번
    EXPECT_FLOAT_EQ(intro.focus(), 1.0f);
    EXPECT_FLOAT_EQ(intro.zoom(), 2.0f);       // 정확히 2배 (정수 배율)
    EXPECT_GT(intro.roar(), 0.5f);
    run(intro, 0.6f);                          // 2.3초: 자막이 다 보여요
    EXPECT_FLOAT_EQ(intro.title(), 1.0f);
    EXPECT_EQ(run(intro, 2.1f), 0);            // 4.4초: 끝, 포효는 더 없어요
    EXPECT_FALSE(intro.playing());
    EXPECT_FLOAT_EQ(intro.zoom(), 1.0f);
    EXPECT_FLOAT_EQ(intro.focus(), 0.0f);
    EXPECT_FLOAT_EQ(intro.title(), 0.0f);
}

TEST(BossIntro, SkipJumpsToTheWayBackWithoutRoaring) {
    BossIntro intro;
    intro.start();
    run(intro, 0.5f);
    intro.skip();
    EXPECT_FLOAT_EQ(intro.zoom(), 1.0f);  // 줌을 거치지 않았어요 (돌아오는 부분은 1배에서 시작)
    EXPECT_EQ(run(intro, 0.5f), 0);       // 건너뛴 포효는 안 나요
    EXPECT_TRUE(intro.playing());         // 카메라가 돌아오는 중
    run(intro, 1.0f);
    EXPECT_FALSE(intro.playing());        // 약 1.1초 만에 끝나요
}

TEST(BossIntro, SkipWhileZoomedEasesBackInsteadOfJumping) {
    BossIntro intro;
    intro.start();
    run(intro, 2.0f);  // 2배 줌, 보스를 보는 중
    intro.skip();
    EXPECT_FLOAT_EQ(intro.zoom(), 2.0f);   // 건너뛴 순간 그대로에서
    EXPECT_FLOAT_EQ(intro.focus(), 1.0f);
    EXPECT_FLOAT_EQ(intro.title(), 0.0f);  // 자막은 바로 숨겨요
    run(intro, 0.3f);
    EXPECT_GT(intro.zoom(), 1.0f);         // 부드럽게 1배로 가는 중
    EXPECT_LT(intro.zoom(), 2.0f);
}

}  // namespace
