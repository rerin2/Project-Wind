#pragma once

// 이 파일은 무엇을 하나요?
// 음악 교차 페이드 담당이에요. (명세 5.9 "지역 전환 시 음악 교차 페이드", 17c) SDL 없이 규칙만 있어요.
// 음악 "덱"이 두 개 있어요(옛날 DJ 턴테이블 두 대처럼).
// 새 곡은 쉬고 있는 덱에서 소리 0부터 커지고, 듣던 곡은 같은 시간 동안 작아지다가 0이 되면 멈춰요.
// - 지금 곡을 또 틀어 달라고 하면 아무것도 안 해요 (처음부터 다시 시작하지 않음).
// - 작아지던 곡으로 다시 돌아가면 그 덱이 그 자리에서 다시 커져요 (처음부터 다시 시작하지 않음).
// - 덱 두 개가 모두 바쁜데 세 번째 곡이 오면, 작아지던 덱을 끊고 거기서 새 곡을 시작해요.
// 크기는 "같은 힘" 곡선(sin)을 써서 두 곡이 겹치는 가운데에서 소리가 푹 꺼지지 않아요.
// 앱(SDL 층)은 덱의 generation이 바뀌면 그 덱의 곡을 처음부터 다시 틀어요.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace wind::engine {

class MusicFader {
public:
    struct Deck {
        std::optional<std::size_t> track;  // 이 덱이 트는 곡 (음악 목록 줄 번호), 없으면 조용
        float level = 0.0f;                // 0 → 1 (페이드 진행), 크기는 gain()으로
        std::uint32_t generation = 0;      // 새 곡을 올릴 때마다 1씩 늘어요
    };

    // 이 곡으로 바꿔요 (fade_seconds 동안 교차, 0 이하면 바로)
    void play(std::size_t track, float fade_seconds);
    // 음악을 끄는데, fade_seconds 동안 작아지며 꺼져요
    void stop(float fade_seconds);
    // 시간이 흘러요
    void update(float dt_seconds);

    [[nodiscard]] const Deck& deck(std::size_t index) const { return decks_[index]; }
    // 덱 크기 0~1 ("같은 힘" 곡선)
    [[nodiscard]] float gain(std::size_t index) const;
    // 지금 틀려는(커지는 쪽) 곡
    [[nodiscard]] std::optional<std::size_t> current() const { return decks_[active_].track; }
    static constexpr std::size_t kDecks = 2;

private:
    void set_fade(float fade_seconds) { fade_seconds_ = fade_seconds; }

    std::array<Deck, kDecks> decks_{};
    std::size_t active_ = 0;     // 커지는 덱
    float fade_seconds_ = 1.0f;  // 마지막 요청의 페이드 시간
};

}  // namespace wind::engine
