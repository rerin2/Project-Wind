// 이 파일은 무엇을 하나요?
// 안개 문 그리기 (boss_gate_view.hpp 설명 참고). 값의 이유는 docs/VISUALS.md "Boss fog gate".

#include "game/presentation/boss_gate_view.hpp"

#include "game/world/boss_gate.hpp"

#include <algorithm>
#include <cmath>

namespace wind::game {
namespace {

constexpr float kFadeInSeconds = 0.4f;   // 닫힐 때 짙어지는 시간
constexpr float kFadeOutSeconds = 0.6f;  // 열릴 때 옅어지는 시간 (안개가 천천히 걷혀요)
// 안개 바탕: 차가운 보라 (동굴 수정 청색과 어울리는 색, VISUALS 6.1), 최대 진하기
constexpr engine::Color kFogBase{120, 96, 170, 150};
// 안개 띠: 더 밝은 라벤더, 세 줄이 칸 높이 안에서 일렁여요
constexpr engine::Color kFogBand{196, 176, 236, 110};
constexpr int kBands = 3;
constexpr float kBandHeight = 3.0f;      // 띠 두께 (픽셀)
constexpr float kBandSwing = 3.0f;       // 띠가 위아래로 움직이는 폭 (픽셀)
constexpr float kBandSpeed = 2.2f;       // 일렁임 빠르기 (라디안/초)

// 색의 진하기(알파)에 짙기를 곱해요
engine::Color faded(engine::Color color, float amount) {
    color.a = static_cast<std::uint8_t>(std::clamp(static_cast<float>(color.a) * amount, 0.0f, 255.0f));
    return color;
}

}  // namespace

void BossGateView::update(float dt_seconds, const std::vector<BossGate>& gates) {
    opacity_.resize(gates.size(), 0.0f);
    clock_ += dt_seconds;
    for (std::size_t i = 0; i < gates.size(); ++i) {
        float& o = opacity_[i];
        if (gates[i].closed()) {
            o = std::min(1.0f, o + dt_seconds / kFadeInSeconds);   // 짙어져요
        } else {
            o = std::max(0.0f, o - dt_seconds / kFadeOutSeconds);  // 걷혀요
        }
    }
}

void BossGateView::queue(const engine::Camera2D& camera, const std::vector<BossGate>& gates, float tile_size,
                         engine::RenderQueue& queue) const {
    const float size = tile_size;
    for (std::size_t i = 0; i < gates.size() && i < opacity_.size(); ++i) {
        const float o = opacity_[i];
        if (o <= 0.0f) continue;  // 다 걷힌 문
        for (const auto& tile : gates[i].tiles()) {
            const engine::Vec2 world{static_cast<float>(tile.x) * size, static_cast<float>(tile.y) * size};
            const engine::Vec2 screen = camera.world_to_screen(world);
            const float sort_y = world.y + size;  // 칸 아래쪽 = 발 위치처럼 줄 서요 (앞의 주인공이 가려지지 않게)
            queue.push_fill(engine::DrawLayer::YSorted, sort_y, {screen.x, screen.y, size, size}, faded(kFogBase, o));
            for (int band = 0; band < kBands; ++band) {
                // 띠마다 높이와 일렁임 박자를 다르게 (칸마다도 조금씩 어긋나게)
                const float phase = clock_ * kBandSpeed + static_cast<float>(band * 2 + tile.y);
                const float y = size * (static_cast<float>(band) + 0.5f) / static_cast<float>(kBands) +
                                std::sin(phase) * kBandSwing - kBandHeight * 0.5f;
                queue.push_fill(engine::DrawLayer::YSorted, sort_y, {screen.x, screen.y + y, size, kBandHeight},
                                faded(kFogBand, o));
            }
        }
    }
}

}  // namespace wind::game
