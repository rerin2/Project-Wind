#pragma once

// 이 파일은 무엇을 하나요?
// 효과음 "칸" 고르기 담당이에요. (명세 5.9, 17c) SDL 없이 규칙만 있어서 테스트할 수 있어요.
// 소리 장치에는 효과음 칸이 정해진 수(예: 16개)만 있어요. 소리를 낼 때마다 이 규칙으로 칸을 골라요.
//  1) 같은 소리가 이미 max_voices개 나고 있으면 → 그중 가장 먼저 시작한 칸을 끊고 다시 써요
//     (칼을 빠르게 휘둘러도 같은 소리가 쌓여 너무 커지지 않아요)
//  2) 아니면 빈 칸을 써요
//  3) 빈 칸이 없으면 → 모든 칸 중 가장 먼저 시작한 칸을 끊고 써요
// 음높이도 여기서 정해요: 1 ± pitch_jitter 안에서 무작위 (같은 소리가 덜 지루하게).
// 칸이 언제 비는지는 소리 길이 ÷ 음높이로 계산해요(빠르게 재생하면 빨리 끝나요).

#include <cstddef>
#include <cstdint>
#include <optional>
#include <random>
#include <vector>

namespace wind::engine {

class VoicePool {
public:
    // 고른 결과: 몇 번 칸에서, 어떤 음높이(1 = 원래대로)로 낼지
    struct Pick {
        std::size_t voice = 0;
        float pitch = 1.0f;
        bool stole = false;  // 나고 있던 소리를 끊었나요
    };

    // voice_count: 칸 수(1 이상), seed: 음높이 무작위 씨앗 (테스트는 같은 씨앗으로 같은 결과)
    VoicePool(std::size_t voice_count, std::uint32_t seed);

    // sound: 소리 목록의 줄 번호, length_seconds: 원래 음높이로 낼 때 길이
    Pick pick(std::size_t sound, float length_seconds, int max_voices, float pitch_jitter);
    // 시간이 흘러요 (끝난 칸은 저절로 비어요)
    void update(float dt_seconds);

    // 지금 나고 있는 칸 수 / 이 소리가 나고 있는 칸 수
    [[nodiscard]] std::size_t busy_count() const;
    [[nodiscard]] std::size_t playing(std::size_t sound) const;
    [[nodiscard]] std::size_t size() const { return voices_.size(); }

private:
    struct Voice {
        std::optional<std::size_t> sound;  // 비었으면 없음
        double started = 0.0;              // 시작한 시각
        double ends = 0.0;                 // 끝나는 시각
    };

    [[nodiscard]] bool busy(const Voice& voice) const { return voice.sound && voice.ends > now_; }
    // 조건에 맞는 칸 중 가장 먼저 시작한 칸 (없으면 nullopt)
    [[nodiscard]] std::optional<std::size_t> oldest(std::optional<std::size_t> of_sound) const;

    std::vector<Voice> voices_;
    double now_ = 0.0;  // 몇 시간 켜 두어도 시간이 뭉개지지 않게 double
    std::mt19937 rng_;
};

}  // namespace wind::engine
