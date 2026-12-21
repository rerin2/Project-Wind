// 이 파일은 무엇을 하나요?
// 보스 싸움 연출(BossShow)을 숙제 검사(테스트)해요. (19c)
// - 싸움이 시작되면 등장 장면, 보스 곡. 바는 등장 장면 뒤에 빈 바에서 차올라요
// - 이기면 하얀 번쩍임, 잠깐 정적 뒤 맵 곡. 지면 바로 맵 곡, 번쩍임 없음
// - 번쩍임 설정 0이면 하얀 화면도 없어요
// - 보스 빛은 싸우는 동안만, 포효하면 더 크고 밝아요
#include "game/presentation/boss_show.hpp"

#include "game/monsters/monster.hpp"

#include <gtest/gtest.h>

namespace {

using wind::game::BossShow;
using wind::game::Monster;

constexpr float kDt = 1.0f / 60.0f;

Monster make_queen() {
    wind::combat::MonsterData data;
    data.name = "여왕";
    data.max_hp = 100;
    data.attacks.resize(1);
    data.attack_range = 40.0f;
    data.boss = wind::combat::BossData{"", "boss", "동굴의 주인", "boss_roar"};
    data.enrage = wind::combat::EnrageData{0.5f, 1.35f};
    return Monster("queen", data, {100.0f, 100.0f});
}

// seconds 동안 화면 장마다 흘려요
void run(BossShow& show, const Monster* boss, float seconds) {
    for (float t = 0.0f; t < seconds; t += kDt) show.update(kDt, boss);
}

TEST(BossShow, QuietUntilAFightStarts) {
    BossShow show;
    run(show, nullptr, 1.0f);
    EXPECT_FALSE(show.intro_playing());
    EXPECT_EQ(show.music("cave"), "cave");
    const auto hud = show.hud();
    EXPECT_FLOAT_EQ(hud.bar_alpha, 0.0f);
    EXPECT_FLOAT_EQ(hud.letterbox, 0.0f);
    EXPECT_FALSE(show.light(nullptr, {}).has_value());
}

TEST(BossShow, IntroThenTheBarFillsUp) {
    BossShow show;
    const Monster queen = make_queen();
    show.start_fight(queen);
    EXPECT_TRUE(show.intro_playing());
    EXPECT_EQ(show.music("cave"), "boss");  // 보스 곡
    run(show, &queen, 2.0f);
    auto hud = show.hud();
    EXPECT_FLOAT_EQ(hud.letterbox, 1.0f);
    EXPECT_GT(hud.title, 0.0f);
    EXPECT_EQ(hud.name, "여왕");
    EXPECT_EQ(hud.epithet, "동굴의 주인");
    EXPECT_FLOAT_EQ(hud.bar_alpha, 0.0f);  // 등장 장면 동안 바는 없어요
    run(show, &queen, 2.5f);               // 4.5초: 등장 장면 끝
    EXPECT_FALSE(show.intro_playing());
    run(show, &queen, 0.1f);
    hud = show.hud();
    EXPECT_GT(hud.bar_alpha, 0.0f);
    EXPECT_LT(hud.bar, 1.0f);  // 빈 바에서 차오르는 중
    run(show, &queen, 1.5f);
    hud = show.hud();
    EXPECT_FLOAT_EQ(hud.bar_alpha, 1.0f);
    EXPECT_FLOAT_EQ(hud.bar, 1.0f);
    EXPECT_FLOAT_EQ(hud.enrage_mark, 0.5f);  // 성나는 자리 눈금
    EXPECT_FALSE(hud.enraged);
}

TEST(BossShow, WinningFlashesAndRestsTheMusic) {
    BossShow show;
    Monster queen = make_queen();
    show.start_fight(queen);
    run(show, &queen, 6.0f);
    (void)queen.take_damage(100);  // 쓰러졌어요
    show.end_fight(true);
    EXPECT_FALSE(show.fighting());
    EXPECT_GT(show.hud().flash, 0.5f);
    EXPECT_EQ(show.music("cave"), "");  // 잠깐 정적
    run(show, &queen, 3.0f);
    EXPECT_FLOAT_EQ(show.hud().flash, 0.0f);
    EXPECT_EQ(show.music("cave"), "cave");  // 맵 곡이 돌아와요
    run(show, &queen, 3.0f);
    EXPECT_FLOAT_EQ(show.hud().bar_alpha, 0.0f);  // 꼬리가 0까지 줄고 바가 사라졌어요
    EXPECT_FALSE(show.light(&queen, {}).has_value());
}

TEST(BossShow, HeroFallingEndsTheFightWithoutFlash) {
    BossShow show;
    const Monster queen = make_queen();
    show.start_fight(queen);
    run(show, &queen, 6.0f);
    show.end_fight(false);
    EXPECT_FLOAT_EQ(show.hud().flash, 0.0f);
    EXPECT_EQ(show.music("cave"), "cave");  // 바로 맵 곡
    run(show, &queen, 1.0f);
    EXPECT_FLOAT_EQ(show.hud().bar_alpha, 0.0f);
}

TEST(BossShow, FlashFollowsTheAccessibilitySetting) {
    BossShow show;
    show.set_flash_strength(0.0f);
    const Monster queen = make_queen();
    show.start_fight(queen);
    show.end_fight(true);
    EXPECT_FLOAT_EQ(show.hud().flash, 0.0f);
}

TEST(BossShow, LightGrowsWhenSheRoars) {
    BossShow show;
    const Monster queen = make_queen();
    show.start_fight(queen);
    const auto calm = show.light(&queen, {10.0f, 20.0f});
    ASSERT_TRUE(calm.has_value());
    EXPECT_FLOAT_EQ(calm->position.x, 10.0f);
    run(show, &queen, 1.8f);  // 포효 중
    EXPECT_TRUE(show.take_roar());
    EXPECT_EQ(show.roar_sfx(), "boss_roar");
    const auto roar = show.light(&queen, {10.0f, 20.0f});
    ASSERT_TRUE(roar.has_value());
    EXPECT_GT(roar->radius, calm->radius);
    EXPECT_GT(roar->intensity, calm->intensity);
}

}  // namespace
