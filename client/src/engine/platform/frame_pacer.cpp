// 이 파일은 무엇을 하나요?
// 프레임 제한: 다음 장 시각까지 기다리기. (17b)

#include "engine/platform/frame_pacer.hpp"

#include <SDL3/SDL.h>

namespace wind::engine {
namespace {
constexpr std::uint64_t kNanosPerSecond = 1'000'000'000ULL;
}

void FramePacer::set_limit(int frames_per_second) {
    limit_ = frames_per_second > 0 ? frames_per_second : 0;
    frame_ns_ = limit_ > 0 ? kNanosPerSecond / static_cast<std::uint64_t>(limit_) : 0;
    next_ns_ = 0;  // 새 박자로 처음부터 세요
}

void FramePacer::wait() {
    if (frame_ns_ == 0) return;  // 제한 없음
    const std::uint64_t now = SDL_GetTicksNS();
    // 처음이거나 한 장 넘게 밀렸으면 지금을 기준으로 다시 세요 (몰아서 그리지 않게)
    if (next_ns_ == 0 || now > next_ns_ + frame_ns_) next_ns_ = now;
    if (now < next_ns_) SDL_DelayPrecise(next_ns_ - now);  // 남은 시간만큼 쉬어요
    next_ns_ += frame_ns_;  // 다음 장 시각
}

}  // namespace wind::engine
