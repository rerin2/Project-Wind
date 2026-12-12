// 이 파일은 무엇을 하나요?
// 음악 덱 두 개의 교차 페이드를 실제로 계산하는 곳이에요. 규칙은 music_fader.hpp에 있어요.

#include "engine/audio/music_fader.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace wind::engine {

void MusicFader::play(std::size_t track, float fade_seconds) {
    set_fade(fade_seconds);
    if (decks_[active_].track == track) return;  // 이미 이 곡이 (커지며) 나오고 있어요
    const std::size_t other = 1 - active_;
    if (decks_[other].track == track) {  // 작아지던 곡으로 돌아가요: 그 자리에서 다시 커져요
        active_ = other;
        return;
    }
    // 새 곡: 쉬는(또는 작아지던) 덱에 올려서 0부터 키워요
    Deck& deck = decks_[other];
    deck.track = track;
    deck.level = 0.0f;
    ++deck.generation;
    active_ = other;
}

void MusicFader::stop(float fade_seconds) {
    set_fade(fade_seconds);
    if (!decks_[active_].track) return;  // 이미 조용해지는 중
    // 빈 덱을 "커지는 쪽"으로 삼으면, 듣던 곡은 작아지다가 멈춰요
    const std::size_t other = 1 - active_;
    Deck& deck = decks_[other];
    if (deck.track) ++deck.generation;  // 작아지던 다른 곡은 바로 끊어요 (덱을 비우니까)
    deck.track.reset();
    deck.level = 0.0f;
    active_ = other;
}

void MusicFader::update(float dt_seconds) {
    // 이번 장에 움직일 양 (페이드 시간이 0 이하면 한 번에 끝)
    const float step = fade_seconds_ > 0.0f ? std::max(dt_seconds, 0.0f) / fade_seconds_ : 1.0f;
    for (std::size_t i = 0; i < kDecks; ++i) {
        Deck& deck = decks_[i];
        if (!deck.track) {
            deck.level = 0.0f;
            continue;
        }
        if (i == active_) {
            deck.level = std::min(1.0f, deck.level + step);  // 커지는 덱
        } else {
            deck.level = std::max(0.0f, deck.level - step);  // 작아지는 덱
            if (deck.level <= 0.0f) deck.track.reset();      // 다 작아지면 멈춰요
        }
    }
}

float MusicFader::gain(std::size_t index) const {
    const Deck& deck = decks_[index];
    if (!deck.track) return 0.0f;
    // "같은 힘" 곡선: 한쪽 sin, 다른 쪽 cos 꼴이라 두 크기의 제곱 합이 늘 1이에요
    return std::sin(std::clamp(deck.level, 0.0f, 1.0f) * std::numbers::pi_v<float> * 0.5f);
}

}  // namespace wind::engine
