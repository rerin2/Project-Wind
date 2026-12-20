// 이 파일은 무엇을 하나요?
// 마을 사람 그리기: 숨 쉬기, 눈 깜빡임, 그림자, 말풍선, 퀘스트 표시.
// 수치의 이유는 docs/VISUALS.md "Village and people" 절에 있어요.

#include "game/presentation/npc_view.hpp"

#include "engine/tween/easing.hpp"
#include "game/presentation/shadow_drawing.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace wind::game {
namespace {

constexpr float kBreathSeconds = 2.4f;      // 숨 한 번 (들이쉬기 + 내쉬기)
constexpr float kBlinkEverySeconds = 3.7f;  // 눈 깜빡임 사이 (숨과 박자가 어긋나게)
constexpr float kBlinkSeconds = 0.12f;      // 눈을 감고 있는 시간
constexpr float kPersonOffset = 1.3f;       // 사람마다 시계를 이만큼 어긋나게 (다 같이 깜빡이지 않게)
constexpr int kBreathFrame = 1;
constexpr int kBlinkFrame = 2;
constexpr engine::Vec2 kShadowSize{22.0f, 8.0f};  // 주인공 그림자와 같은 크기
constexpr float kBubblePopPerSecond = 6.0f;  // 말풍선이 나타나고 사라지는 빠르기 (약 0.17초)
constexpr int kBubbleCell = 16;              // 말풍선과 퀘스트 표시 그림 한 칸
constexpr float kBubbleGap = 2.0f;           // 머리와 말풍선 사이
constexpr float kBubbleBob = 1.5f;           // 둥실거리는 높이 (픽셀)
constexpr float kBubbleBobHz = 0.9f;

}  // namespace

NpcView::NpcView(const std::vector<Npc>& npcs, std::vector<engine::TextureHandle> sprites,
                 engine::TextureHandle shadow, engine::TextureHandle bubble, engine::TextureHandle marks)
    : npcs_(&npcs), sprites_(std::move(sprites)), shadow_(shadow), bubble_(bubble), marks_texture_(marks) {
    sprites_.resize(npcs.size());  // 그림이 모자라면 빈 번호표 (그 사람만 안 보여요)
    marks_.resize(npcs.size());
}

void NpcView::set_marks(const std::vector<QuestMark>& marks) {
    for (std::size_t i = 0; i < marks_.size(); ++i) {
        const QuestMark mark = i < marks.size() ? marks[i] : QuestMark::None;
        if (mark != marks_[i].mark) marks_[i] = {mark, 0.0f};  // 바뀌었으면 처음부터 다시 톡
    }
}

float NpcView::mark_amount(std::size_t index) const {
    const auto& pop = marks_[index];
    if (pop.mark == QuestMark::None) return 0.0f;
    return pop.amount * (bubble_over_ == index ? 1.0f - bubble_amount_ : 1.0f);  // 말풍선과 겹치지 않게
}

void NpcView::update(float dt_seconds, std::optional<std::size_t> near) {
    clock_ += dt_seconds;
    // 다른 사람에게 다가가면 말풍선이 그 사람 위에서 처음부터 다시 톡 나타나요
    if (near && near != bubble_over_) {
        bubble_over_ = near;
        bubble_amount_ = 0.0f;
    }
    const float step = kBubblePopPerSecond * dt_seconds;
    bubble_amount_ = std::clamp(bubble_amount_ + (near ? step : -step), 0.0f, 1.0f);
    if (bubble_amount_ <= 0.0f && !near) bubble_over_.reset();
    for (auto& pop : marks_) pop.amount = std::min(1.0f, pop.amount + step);
}

int NpcView::frame_of(std::size_t index) const {
    const float time = clock_ + static_cast<float>(index) * kPersonOffset;
    if (std::fmod(time, kBlinkEverySeconds) > kBlinkEverySeconds - kBlinkSeconds) return kBlinkFrame;
    return std::fmod(time, kBreathSeconds) >= kBreathSeconds * 0.5f ? kBreathFrame : 0;
}

void NpcView::queue(const engine::Camera2D& camera, engine::RenderQueue& queue) const {
    for (std::size_t i = 0; i < npcs_->size(); ++i) {
        const Npc& npc = (*npcs_)[i];
        const auto& strip = npc.data.sprite;
        queue_shadow(camera, shadow_, npc.feet, kShadowSize, queue);
        const engine::Vec2 screen = camera.world_to_screen(npc.feet);
        engine::SpriteDraw sprite;
        sprite.texture = sprites_[i];
        sprite.source = {frame_of(i) * strip.frame_width, 0, strip.frame_width, strip.frame_height};
        sprite.dest = {std::round(screen.x - static_cast<float>(strip.origin_x)),
                       std::round(screen.y - static_cast<float>(strip.origin_y)),
                       static_cast<float>(strip.frame_width), static_cast<float>(strip.frame_height)};
        queue.push_sprite(engine::DrawLayer::YSorted, npc.feet.y, sprite);  // 주인공과 발 높이로 줄 서요
    }
    for (std::size_t i = 0; i < npcs_->size(); ++i) {  // 퀘스트 표시 (그림 칸 = 표시 번호 - 1)
        const float amount = mark_amount(i);
        if (amount > 0.0f) {
            queue_floating(camera, (*npcs_)[i], marks_texture_, static_cast<int>(marks_[i].mark) - 1, amount, queue);
        }
    }
    if (bubble_over_ && bubble_amount_ > 0.0f) queue_floating(camera, (*npcs_)[*bubble_over_], bubble_, 0, bubble_amount_, queue);
}

// 아래 끝을 중심으로 톡 커지고(OutBack), 다 나타나면 천천히 둥실거려요
void NpcView::queue_floating(const engine::Camera2D& camera, const Npc& npc, engine::TextureHandle texture, int frame,
                             float amount, engine::RenderQueue& queue) const {
    const float scale = engine::ease(engine::Ease::OutBack, amount);
    const float bob = std::sin(clock_ * kBubbleBobHz * 2.0f * std::numbers::pi_v<float>) * kBubbleBob;
    const engine::Vec2 tip = camera.world_to_screen(npc.feet) -
                             engine::Vec2{0.0f, static_cast<float>(npc.data.sprite.origin_y) + kBubbleGap - bob};
    const float size = std::round(static_cast<float>(kBubbleCell) * scale);
    engine::SpriteDraw sprite;
    sprite.texture = texture;
    sprite.source = {frame * kBubbleCell, 0, kBubbleCell, kBubbleCell};
    sprite.dest = {std::round(tip.x - size * 0.5f), std::round(tip.y - size), size, size};
    queue.push_sprite(engine::DrawLayer::Glow, npc.feet.y, sprite);  // 조명 뒤라 밤에도 잘 보여요
}

}  // namespace wind::game
