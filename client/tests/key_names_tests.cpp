// 이 파일은 무엇을 하나요?
// 키 이름표(17b)를 숙제 검사해요: 모든 키가 이름을 갖고, 이름 → 키 → 이름이 되돌아오는지.
#include "engine/input/key_names.hpp"

#include <gtest/gtest.h>

#include <cstddef>
#include <set>
#include <string>

namespace {

using wind::engine::Key;
using wind::engine::key_from_id;
using wind::engine::key_id;
using wind::engine::key_label;

constexpr std::size_t kKeyCount = static_cast<std::size_t>(Key::Count);

// 진짜 키는 모두 겹치지 않는 id와 화면 이름이 있고, id로 다시 찾으면 같은 키예요
TEST(KeyNames, EveryKeyRoundTripsThroughItsId) {
    std::set<std::string> ids;
    for (std::size_t i = 1; i < kKeyCount; ++i) {
        const auto key = static_cast<Key>(i);
        const std::string id(key_id(key));
        EXPECT_FALSE(id.empty()) << i;
        EXPECT_NE(key_label(key), "?") << id;
        EXPECT_TRUE(ids.insert(id).second) << "duplicate id " << id;
        EXPECT_EQ(key_from_id(id), key) << id;
    }
}

TEST(KeyNames, LettersDigitsAndArrows) {
    EXPECT_EQ(key_id(Key::A), "a");
    EXPECT_EQ(key_label(Key::M), "M");
    EXPECT_EQ(key_id(Key::Num0), "0");
    EXPECT_EQ(key_label(Key::Up), "↑");
    EXPECT_EQ(key_from_id("space"), Key::Space);
    EXPECT_EQ(key_from_id("ctrl"), Key::Ctrl);
}

// 모르는 이름, 대문자, 빈 이름은 없어요 (파일은 늘 소문자로 써요)
TEST(KeyNames, UnknownIdsAreRejected) {
    EXPECT_FALSE(key_from_id("").has_value());
    EXPECT_FALSE(key_from_id("A").has_value());
    EXPECT_FALSE(key_from_id("f9").has_value());
    EXPECT_FALSE(key_from_id("space ").has_value());
    EXPECT_EQ(key_id(Key::Unknown), "");
    EXPECT_EQ(key_label(Key::Count), "?");
}

}  // namespace
