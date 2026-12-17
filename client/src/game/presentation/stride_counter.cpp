// 이 파일은 무엇을 하나요?
// 걸음 세기 (17d). 설명은 stride_counter.hpp에 있어요.

#include "game/presentation/stride_counter.hpp"

#include <algorithm>
#include <cmath>

namespace wind::game {
namespace {
constexpr float kMinStride = 1.0f;  // 0이나 음수가 와도 매 장 소리가 나지 않게
}  // namespace

StrideCounter::StrideCounter(float stride) : stride_(std::max(stride, kMinStride)), walked_(stride_ * 0.5f) {}

bool StrideCounter::advance(float distance) {
    if (!(distance > 0.0f)) return false;  // 0, 음수, NaN은 무시
    walked_ += distance;
    if (walked_ < stride_) return false;
    walked_ = std::fmod(walked_, stride_);  // 한 장이 아주 길었어도 남은 거리만 이어가요
    return true;
}

void StrideCounter::reset() { walked_ = stride_ * 0.5f; }

}  // namespace wind::game
