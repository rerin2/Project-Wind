// 이 파일은 무엇을 하나요?
// 메뉴 소리 고르기(pick_ui_cue)를 테스트해요. (17c)
#include "game/ui/ui_sound_cue.hpp"

#include "engine/input/input_state.hpp"
#include "game/input/input_bindings.hpp"

#include <gtest/gtest.h>

#include <initializer_list>

namespace {

using wind::engine::InputState;
using wind::engine::Key;
using wind::game::InputBindings;
using wind::game::UiCue;
using wind::game::UiCueKeys;

// 이번 장에 이 키들을 눌렀을 때 고른 소리
std::optional<UiCue> cue_for(std::initializer_list<Key> keys, UiCueKeys mode) {
    const auto bindings = InputBindings::defaults();
    InputState input;
    input.begin_frame();
    for (const Key key : keys) input.set_key(key, true);
    return wind::game::pick_ui_cue(input, bindings, mode);
}

TEST(UiSoundCue, MenuKeys) {
    EXPECT_EQ(cue_for({Key::Up}, UiCueKeys::Menu), UiCue::Move);
    EXPECT_EQ(cue_for({Key::D}, UiCueKeys::Menu), UiCue::Move);  // 이동 키도 메뉴를 움직여요
    EXPECT_EQ(cue_for({Key::Tab}, UiCueKeys::Menu), UiCue::Move);
    EXPECT_EQ(cue_for({Key::Enter}, UiCueKeys::Menu), UiCue::Confirm);
    EXPECT_EQ(cue_for({Key::E}, UiCueKeys::Menu), UiCue::Confirm);
    EXPECT_EQ(cue_for({Key::J}, UiCueKeys::Menu), UiCue::Confirm);
    EXPECT_EQ(cue_for({Key::Escape}, UiCueKeys::Menu), UiCue::Back);
    EXPECT_FALSE(cue_for({}, UiCueKeys::Menu));
    EXPECT_FALSE(cue_for({Key::F3}, UiCueKeys::Menu));
}

// 여러 키를 같이 누르면 소리는 하나: 뒤로 > 정하기 > 움직이기
TEST(UiSoundCue, OneCuePerFrame) {
    EXPECT_EQ(cue_for({Key::Up, Key::Enter, Key::Escape}, UiCueKeys::Menu), UiCue::Back);
    EXPECT_EQ(cue_for({Key::Up, Key::Enter}, UiCueKeys::Menu), UiCue::Confirm);
}

// 설정 화면: E·J·Tab은 안 써요
TEST(UiSoundCue, SettingsKeys) {
    EXPECT_EQ(cue_for({Key::Left}, UiCueKeys::Settings), UiCue::Move);
    EXPECT_EQ(cue_for({Key::Enter}, UiCueKeys::Settings), UiCue::Confirm);
    EXPECT_FALSE(cue_for({Key::E}, UiCueKeys::Settings));
    EXPECT_FALSE(cue_for({Key::Tab}, UiCueKeys::Settings));
}

// 이름 입력: 글자 키(W·E·J)와 방향키는 조용, Enter·Esc만
TEST(UiSoundCue, TypingKeys) {
    EXPECT_FALSE(cue_for({Key::W}, UiCueKeys::Typing));
    EXPECT_FALSE(cue_for({Key::E}, UiCueKeys::Typing));
    EXPECT_FALSE(cue_for({Key::Up}, UiCueKeys::Typing));
    EXPECT_EQ(cue_for({Key::Enter}, UiCueKeys::Typing), UiCue::Confirm);
    EXPECT_EQ(cue_for({Key::Escape}, UiCueKeys::Typing), UiCue::Back);
}

TEST(UiSoundCue, SoundIds) {
    EXPECT_EQ(wind::game::ui_cue_sound(UiCue::Move), "ui_move");
    EXPECT_EQ(wind::game::ui_cue_sound(UiCue::Confirm), "ui_confirm");
    EXPECT_EQ(wind::game::ui_cue_sound(UiCue::Back), "ui_back");
}

}  // namespace
