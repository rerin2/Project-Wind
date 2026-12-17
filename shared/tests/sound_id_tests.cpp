// 이 파일은 무엇을 하나요?
// 소리 id 규칙(sound_id)을 시험해요. (17d)
// - 소문자·숫자·밑줄만, 1~32글자
// - 없어도 되는 칸 읽기: 없으면 빈손, 틀리면 공책에 칸 주소가 적혀요
#include "wind/content/sound_id.hpp"

#include "wind/content/error_list.hpp"
#include "wind/content/json_reader.hpp"

#include <gtest/gtest.h>

#include <string>

namespace {

using nlohmann::json;
using wind::content::ErrorList;
using wind::content::is_valid_sound_id;
using wind::content::JsonReader;
using wind::content::read_optional_sound_id;

// 맞는 모양과 틀린 모양
TEST(SoundId, AcceptsOnlyLowercaseDigitsAndUnderscore) {
    EXPECT_TRUE(is_valid_sound_id("swing"));
    EXPECT_TRUE(is_valid_sound_id("step_grass"));
    EXPECT_TRUE(is_valid_sound_id("hit2"));
    EXPECT_TRUE(is_valid_sound_id(std::string(32, 'a')));

    EXPECT_FALSE(is_valid_sound_id(""));
    EXPECT_FALSE(is_valid_sound_id(std::string(33, 'a')));
    EXPECT_FALSE(is_valid_sound_id("Swing"));
    EXPECT_FALSE(is_valid_sound_id("audio/sfx/swing.wav"));
    EXPECT_FALSE(is_valid_sound_id("step grass"));
}

// 칸이 없으면 오류 없이 빈손, 있으면 읽고, 틀리면 "주소.칸" 오류
TEST(SoundId, ReadsOptionalField) {
    ErrorList errors;
    const json doc{{"sfx", "swing"}, {"bad", "../x.wav"}, {"number", 3}};
    JsonReader reader(doc, "a.json", "tiles[1]", errors);

    EXPECT_EQ(read_optional_sound_id(reader, "sfx"), std::optional<std::string>{"swing"});
    EXPECT_FALSE(read_optional_sound_id(reader, "missing").has_value());
    EXPECT_TRUE(errors.empty());

    EXPECT_FALSE(read_optional_sound_id(reader, "bad").has_value());
    EXPECT_FALSE(read_optional_sound_id(reader, "number").has_value());
    ASSERT_EQ(errors.items().size(), 2u);
    EXPECT_EQ(errors.items()[0].field, "tiles[1].bad");
}

}  // namespace
