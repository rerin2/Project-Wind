#pragma once

// 이 파일은 무엇을 하나요?
// 프레임 제한 담당이에요. (17b) "1초에 최대 N장만 그리기"를 지키려고 한 장을 그린 뒤 남은 시간만큼 쉬어요.
// - 다음 장을 그릴 시각을 정해 두고, 그 시각까지 기다려요(정확하게 기다리는 SDL_DelayPrecise).
// - 너무 늦어지면(한 장보다 더 밀리면) 따라잡으려고 몰아서 그리지 않고 지금부터 다시 세요.
// - 0 = 제한 없음(기다리지 않아요). VSync가 켜져 있으면 모니터 박자가 먼저 막을 수 있어요.
// 게임 결과는 바뀌지 않아요: 시뮬레이션은 고정 박자 시계로 돌아요.

#include <cstdint>

namespace wind::engine {

class FramePacer {
public:
    // 초당 최대 장 수 (0 이하 = 제한 없음)
    void set_limit(int frames_per_second);
    // 한 장을 다 그린 뒤 불러요. 제한이 있으면 다음 장 시각까지 쉬어요
    void wait();
    [[nodiscard]] int limit() const { return limit_; }

private:
    int limit_ = 0;
    std::uint64_t frame_ns_ = 0;  // 한 장에 쓸 시간 (나노초)
    std::uint64_t next_ns_ = 0;   // 다음 장을 시작할 시각 (0 = 아직 모름)
};

}  // namespace wind::engine
