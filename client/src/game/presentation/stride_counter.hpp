#pragma once

// 이 파일은 무엇을 하나요?
// 걸은 거리를 세다가 "한 걸음"이 될 때마다 알려 줘요. (17d 발소리)
// 시간 대신 거리로 세서, 빨리 달리면 걸음이 더 잦아져요.
// 멈췄다 다시 걸으면 반 걸음 뒤에 첫 발소리가 나요 (출발하자마자 소리가 늦지 않게).

namespace wind::game {

class StrideCounter {
public:
    // stride: 한 걸음 거리 (픽셀, 0보다 커야 해요)
    explicit StrideCounter(float stride);

    // distance만큼 더 걸었어요. 이번에 한 걸음을 채웠으면 true (한 번에 여러 걸음이어도 한 번만)
    bool advance(float distance);
    // 멈췄어요: 다음 출발은 반 걸음부터
    void reset();

private:
    float stride_;
    float walked_;  // 마지막 걸음 뒤 걸은 거리
};

}  // namespace wind::game
