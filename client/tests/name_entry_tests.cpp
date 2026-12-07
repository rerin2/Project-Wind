// 이 파일은 무엇을 하나요?
// 새 게임 이름 입력 규칙(17a)을 숙제 검사(테스트)해요:
// 글자 붙이기·12글자 상한·Backspace·조합 중에는 Enter 무시·빈 이름은 "나비".
#include "game/ui/name_entry.hpp"

#include <gtest/gtest.h>

namespace {

using wind::game::NameEntry;
using Kind = NameEntry::Result::Kind;

TEST(NameEntry, TypesAndConfirmsTrimmedName) {
    NameEntry entry;
    (void)entry.handle(" 바람", false, 0, false, false);
    (void)entry.handle("이 ", false, 0, false, false);
    EXPECT_EQ(entry.text(), " 바람이 ");
    EXPECT_EQ(entry.length(), 5u);
    const auto result = entry.handle("", false, 0, true, false);
    EXPECT_EQ(result.kind, Kind::Done);
    EXPECT_EQ(result.name, "바람이");  // 앞뒤 공백은 잘라요
}

TEST(NameEntry, EmptyNameBecomesTheDefault) {
    NameEntry entry;
    const auto result = entry.handle("", false, 0, true, false);
    EXPECT_EQ(result.kind, Kind::Done);
    EXPECT_EQ(result.name, "나비");
}

TEST(NameEntry, BackspaceRemovesWholeSyllables) {
    NameEntry entry;
    (void)entry.handle("나비야", false, 0, false, false);
    (void)entry.handle("", false, 2, false, false);
    EXPECT_EQ(entry.text(), "나");
    (void)entry.handle("", false, 5, false, false);  // 더 지울 게 없어도 괜찮아요
    EXPECT_EQ(entry.text(), "");
}

TEST(NameEntry, WhileComposingEnterAndBackspaceBelongToTheIme) {
    NameEntry entry;
    (void)entry.handle("가", false, 0, false, false);
    const auto result = entry.handle("", true, 1, true, true);  // 조합 중: 아무것도 안 해요
    EXPECT_EQ(result.kind, Kind::None);
    EXPECT_EQ(entry.text(), "가");
}

TEST(NameEntry, StopsAtTwelveAndCountsTheRefusal) {
    NameEntry entry;
    (void)entry.handle("가나다라마바사아자차카타", false, 0, false, false);
    EXPECT_EQ(entry.refused_count(), 0u);
    (void)entry.handle("파", false, 0, false, false);
    EXPECT_EQ(entry.length(), 12u);
    EXPECT_EQ(entry.refused_count(), 1u);
}

TEST(NameEntry, EscapeCancels) {
    NameEntry entry;
    EXPECT_EQ(entry.handle("", false, 0, false, true).kind, Kind::Cancel);
}

}  // namespace
