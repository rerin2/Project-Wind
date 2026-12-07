// 이 파일은 무엇을 하나요?
// 주인공 이름 규칙(17a, 명세 8.1)을 숙제 검사(테스트)해요:
// 글자 수는 바이트가 아니라 글자로 세고, 1~12글자, 제어 문자·앞뒤 공백·틀린 UTF-8은 거절해요.
#include "wind/progression/hero_name.hpp"

#include <gtest/gtest.h>

#include <string>

namespace {

using wind::progression::finish_hero_name;
using wind::progression::is_valid_hero_name;
using wind::progression::kDefaultHeroName;
using wind::progression::utf8_length;

TEST(HeroName, CountsCharactersNotBytes) {
    EXPECT_EQ(utf8_length("abc"), 3u);
    EXPECT_EQ(utf8_length("나비"), 2u);          // 6바이트
    EXPECT_EQ(utf8_length("A나🐱"), 3u);         // 1 + 3 + 4바이트
    EXPECT_EQ(utf8_length(""), 0u);
}

TEST(HeroName, RejectsBrokenUtf8) {
    EXPECT_FALSE(utf8_length("\xEB\x82").has_value());      // "나"의 앞 두 바이트만
    EXPECT_FALSE(utf8_length("\x80").has_value());          // 이어지는 바이트로 시작
    EXPECT_FALSE(utf8_length("\xC0\xAF").has_value());      // 너무 긴 표현 ("/")
    EXPECT_FALSE(utf8_length("\xED\xA0\x80").has_value());  // 서로게이트
    EXPECT_FALSE(utf8_length("\xF4\x90\x80\x80").has_value());  // U+10FFFF 넘음
}

TEST(HeroName, AcceptsOneToTwelveCharacters) {
    EXPECT_TRUE(is_valid_hero_name("A"));
    EXPECT_TRUE(is_valid_hero_name("나비"));
    EXPECT_TRUE(is_valid_hero_name("바람 고양이"));  // 가운데 공백은 괜찮아요
    EXPECT_TRUE(is_valid_hero_name("가나다라마바사아자차카타"));  // 12글자
    EXPECT_FALSE(is_valid_hero_name("가나다라마바사아자차카타파"));  // 13글자
    EXPECT_FALSE(is_valid_hero_name(""));
}

TEST(HeroName, RejectsControlsAndEdgeSpaces) {
    EXPECT_FALSE(is_valid_hero_name("a\nb"));
    EXPECT_FALSE(is_valid_hero_name("a\tb"));
    EXPECT_FALSE(is_valid_hero_name(" 나비"));
    EXPECT_FALSE(is_valid_hero_name("나비 "));
    EXPECT_FALSE(is_valid_hero_name("   "));
    EXPECT_FALSE(is_valid_hero_name("a\xE2\x80\xAE" "b"));  // 글을 뒤집는 글자 U+202E (바이트로 써서 컴파일러 경고를 피해요)
    EXPECT_FALSE(is_valid_hero_name("a​b"));  // 폭 없는 공백
    EXPECT_FALSE(is_valid_hero_name("\xEB\x82"));
}

TEST(HeroName, FinishTrimsAndFallsBack) {
    EXPECT_EQ(finish_hero_name("  나비  "), "나비");
    EXPECT_EQ(finish_hero_name("　호랑　"), "호랑");  // 전각 공백도 잘라요
    EXPECT_EQ(finish_hero_name(""), std::string(kDefaultHeroName));
    EXPECT_EQ(finish_hero_name("   "), std::string(kDefaultHeroName));
    EXPECT_EQ(finish_hero_name("a\nb"), std::string(kDefaultHeroName));  // 틀린 글자가 남으면 기본 이름
    EXPECT_TRUE(is_valid_hero_name(kDefaultHeroName));
}

TEST(HeroName, AppendStopsAtTwelveAndDropsBadCharacters) {
    std::string name;
    EXPECT_EQ(wind::progression::append_name_text(name, "나비"), 0u);
    EXPECT_EQ(name, "나비");
    EXPECT_EQ(wind::progression::append_name_text(name, "a\tb"), 1u);  // 탭은 버려요
    EXPECT_EQ(name, "나비ab");
    EXPECT_EQ(wind::progression::append_name_text(name, "\xEB\x82"), 2u);  // 반쪽짜리 글자
    EXPECT_EQ(name, "나비ab");
    EXPECT_EQ(wind::progression::append_name_text(name, "가나다라마바사아자차"), 2u);  // 4 + 8 = 12글자까지만
    EXPECT_EQ(utf8_length(name), 12u);
    EXPECT_EQ(name, "나비ab가나다라마바사아");
}

TEST(HeroName, EraseRemovesWholeCharacters) {
    std::string name = "a나";
    EXPECT_TRUE(wind::progression::erase_last_name_char(name));
    EXPECT_EQ(name, "a");  // 한글 3바이트를 한 번에
    EXPECT_TRUE(wind::progression::erase_last_name_char(name));
    EXPECT_EQ(name, "");
    EXPECT_FALSE(wind::progression::erase_last_name_char(name));
}

}  // namespace
