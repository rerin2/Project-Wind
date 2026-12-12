// 이 파일은 무엇을 하나요?
// 효과음 칸 고르기와 음높이 정하기를 실제로 하는 곳이에요. 규칙은 voice_pool.hpp에 있어요.

#include "engine/audio/voice_pool.hpp"

#include <algorithm>

namespace wind::engine {
namespace {

constexpr float kMinLength = 0.01f;  // 길이 0인 소리도 아주 잠깐은 칸을 차지해요 (같은 장 중복 막기)

}  // namespace

VoicePool::VoicePool(std::size_t voice_count, std::uint32_t seed)
    : voices_(std::max<std::size_t>(voice_count, 1)), rng_(seed) {}

VoicePool::Pick VoicePool::pick(std::size_t sound, float length_seconds, int max_voices, float pitch_jitter) {
    Pick result;
    // 1) 음높이: 1 ± jitter 안에서 고르게 (jitter가 0이면 무작위를 쓰지 않아요)
    if (pitch_jitter > 0.0f) {
        std::uniform_real_distribution<float> spread(-pitch_jitter, pitch_jitter);
        result.pitch = 1.0f + spread(rng_);
    }
    // 2) 칸 고르기
    const auto limit = static_cast<std::size_t>(std::max(max_voices, 1));
    std::optional<std::size_t> chosen;
    if (playing(sound) >= limit) {
        chosen = oldest(sound);  // 같은 소리가 꽉 찼어요: 그중 가장 오래된 것을 끊어요
    } else {
        for (std::size_t i = 0; i < voices_.size(); ++i) {
            if (!busy(voices_[i])) {  // 빈 칸 (앞에서부터)
                chosen = i;
                break;
            }
        }
        if (!chosen) chosen = oldest(std::nullopt);  // 빈 칸이 없어요: 가장 오래된 칸을 끊어요
    }
    result.voice = *chosen;  // 칸이 1개 이상이라 늘 있어요
    result.stole = busy(voices_[result.voice]);
    // 3) 칸 기록: 빠르게(음높이 > 1) 내면 빨리 끝나요
    Voice& voice = voices_[result.voice];
    voice.sound = sound;
    voice.started = now_;
    voice.ends = now_ + std::max(length_seconds, kMinLength) / result.pitch;
    return result;
}

void VoicePool::update(float dt_seconds) { now_ += std::max(dt_seconds, 0.0f); }

std::size_t VoicePool::busy_count() const {
    return static_cast<std::size_t>(std::count_if(voices_.begin(), voices_.end(), [this](const Voice& v) { return busy(v); }));
}

std::size_t VoicePool::playing(std::size_t sound) const {
    return static_cast<std::size_t>(std::count_if(voices_.begin(), voices_.end(),
                                                  [&](const Voice& v) { return busy(v) && *v.sound == sound; }));
}

std::optional<std::size_t> VoicePool::oldest(std::optional<std::size_t> of_sound) const {
    std::optional<std::size_t> best;
    for (std::size_t i = 0; i < voices_.size(); ++i) {
        const Voice& v = voices_[i];
        if (!busy(v)) continue;
        if (of_sound && *v.sound != *of_sound) continue;
        if (!best || v.started < voices_[*best].started) best = i;  // 같으면 앞 칸
    }
    return best;
}

}  // namespace wind::engine
