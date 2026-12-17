// 이 파일은 무엇을 하나요?
// 대화 진행(DialogueBox, 18a)을 숙제 검사해요.
// - 글자가 시간에 맞춰 나오고, 확인을 누르면 한 번에 다 나와요 (한글도 글자 수로 세요)
// - 선택지를 고르면 그쪽 마디로 가고, 막 나온 선택지는 잠깐 확인을 안 받아요
// - 건너뛰기는 선택지 앞에서 멈추고, 선택지 앞에서 한 번 더 누르면 닫혀요
#include "game/ui/dialogue_box.hpp"

#include <gtest/gtest.h>

using wind::game::DialogueBox;
using wind::game::DialogueInput;
using wind::game::DialogueResult;

namespace {

// 인사 -> 질문(물건 / 안녕) -> 물건 얘기 -> 끝
wind::story::Dialogue sample() {
    wind::story::Dialogue d;
    d.id = "sample";
    d.nodes.push_back({"hello", "안녕하세요", 1, {}});
    d.nodes.push_back({"ask", "뭘 도와줄까요", std::nullopt, {{"물건", 2}, {"안녕", std::nullopt}}});
    d.nodes.push_back({"goods", "사과", std::nullopt, {}});
    return d;
}

DialogueBox opened() {
    DialogueBox box;
    box.open(sample());
    return box;
}

// 선택지까지 간 뒤 확인을 받을 수 있게 조금 기다려요
DialogueBox at_choice() {
    auto box = opened();
    box.handle(DialogueInput::Skip);
    box.update(wind::game::kDialogueChoiceGuard + 0.01f);
    return box;
}

}  // namespace

TEST(DialogueBox, LettersAppearOverTime) {
    auto box = opened();
    EXPECT_EQ(box.shown_chars(), 0u);
    EXPECT_EQ(box.update(wind::game::kDialogueSecondsPerChar * 2.5f), 2u);
    EXPECT_EQ(box.shown_chars(), 2u);
    EXPECT_FALSE(box.fully_shown());
    EXPECT_EQ(box.update(10.0f), 3u);  // 오래 걸려도 남은 글자만큼만
    EXPECT_TRUE(box.fully_shown());
}

TEST(DialogueBox, PunctuationPauses) {
    wind::story::Dialogue d;
    d.nodes.push_back({"a", "네. 가", std::nullopt, {}});
    DialogueBox box;
    box.open(d);
    box.update(wind::game::kDialogueSecondsPerChar * 3.5f);  // 쉬지 않으면 3글자가 나올 시간
    EXPECT_EQ(box.shown_chars(), 2u);                         // "네." 뒤에서 쉬어요
}

TEST(DialogueBox, ConfirmRevealsThenAdvances) {
    auto box = opened();
    EXPECT_EQ(box.handle(DialogueInput::Confirm), DialogueResult::Revealed);
    EXPECT_TRUE(box.fully_shown());
    EXPECT_EQ(box.handle(DialogueInput::Confirm), DialogueResult::Advanced);
    EXPECT_EQ(box.node().id, "ask");
    EXPECT_EQ(box.shown_chars(), 0u);
}

TEST(DialogueBox, FreshChoicesIgnoreMashing) {
    auto box = opened();
    box.handle(DialogueInput::Skip);
    ASSERT_TRUE(box.choosing());
    EXPECT_EQ(box.handle(DialogueInput::Confirm), DialogueResult::None);  // 연타는 무시
    box.update(wind::game::kDialogueChoiceGuard + 0.01f);
    EXPECT_EQ(box.handle(DialogueInput::Confirm), DialogueResult::Picked);
    EXPECT_EQ(box.node().id, "goods");
}

TEST(DialogueBox, ChoicesMoveAndCanEndTalk) {
    auto box = at_choice();
    EXPECT_EQ(box.focus(), 0u);
    EXPECT_EQ(box.handle(DialogueInput::Down), DialogueResult::Moved);
    EXPECT_EQ(box.focus(), 1u);
    EXPECT_EQ(box.handle(DialogueInput::Confirm), DialogueResult::Closed);  // "안녕" = 대화 끝
    EXPECT_FALSE(box.is_open());
}

TEST(DialogueBox, ArrowsDoNothingWithoutChoices) {
    auto box = opened();
    EXPECT_EQ(box.handle(DialogueInput::Down), DialogueResult::None);
}

TEST(DialogueBox, SkipStopsAtChoiceThenCloses) {
    auto box = opened();
    EXPECT_EQ(box.handle(DialogueInput::Skip), DialogueResult::Advanced);
    EXPECT_EQ(box.node().id, "ask");
    EXPECT_EQ(box.handle(DialogueInput::Skip), DialogueResult::Closed);
    EXPECT_FALSE(box.is_open());
}

TEST(DialogueBox, SkipWithoutChoicesCloses) {
    auto box = at_choice();
    box.handle(DialogueInput::Confirm);  // 물건 얘기 (마지막 마디)
    EXPECT_EQ(box.handle(DialogueInput::Skip), DialogueResult::Closed);
}

TEST(DialogueBox, ClosedBoxIgnoresEverything) {
    DialogueBox box;
    EXPECT_EQ(box.update(1.0f), 0u);
    EXPECT_EQ(box.handle(DialogueInput::Confirm), DialogueResult::None);
    box.open({});  // 빈 대본은 열리지 않아요
    EXPECT_FALSE(box.is_open());
}

// 상점 열기 (18b): 그 마디에서 끝났을 때만. 건너뛰어도 열려요. 선택지 앞에서 떠나면 안 열려요
TEST(DialogueBox, RemembersWhetherItEndedAtAShop) {
    auto script = sample();
    script.nodes[2].opens_shop = true;
    for (const auto last : {DialogueInput::Confirm, DialogueInput::Skip}) {
        DialogueBox box;
        box.open(script);
        box.handle(DialogueInput::Skip);
        box.update(wind::game::kDialogueChoiceGuard + 0.01f);
        box.handle(DialogueInput::Confirm);  // "물건"
        box.update(10.0f);
        EXPECT_FALSE(box.ended_at_shop());
        EXPECT_EQ(box.handle(last), DialogueResult::Closed);
        EXPECT_TRUE(box.ended_at_shop());
    }
    DialogueBox leaving;
    leaving.open(script);
    leaving.handle(DialogueInput::Skip);
    EXPECT_EQ(leaving.handle(DialogueInput::Skip), DialogueResult::Closed);
    EXPECT_FALSE(leaving.ended_at_shop());
}
