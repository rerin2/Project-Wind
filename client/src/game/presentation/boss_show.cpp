// 이 파일은 무엇을 하나요?
// 보스 싸움 연출 (설명은 boss_show.hpp).

#include "game/presentation/boss_show.hpp"

#include "game/monsters/monster.hpp"

#include <algorithm>

namespace wind::game {
namespace {

// 보스 바: 꼬리는 일반 바(1.2)보다 천천히 따라 줄고, 처음엔 빈 바가 차올라요
DelayedBarTuning boss_bar_tuning() {
    DelayedBarTuning tuning;
    tuning.trail_delay_seconds = 0.4f;
    tuning.trail_speed = 0.5f;
    tuning.fill_speed = 1.2f;  // 빈 바가 약 0.8초에 가득
    return tuning;
}

constexpr float kBarFadeIn = 2.5f;      // 바 나타나기 빠르기 (1초에, 0.4초쯤)
constexpr float kBarFadeOut = 1.2f;     // 바 사라지기 빠르기 (0.8초쯤)
constexpr float kFlashFade = 1.8f;      // 하얀 번쩍임 줄어드는 빠르기 (약 0.55초)
constexpr float kQuietSeconds = 2.5f;   // 이긴 뒤 조용히 있는 시간 (보스 곡이 1.5초에 걸쳐 꺼지고 잠깐 정적)
// 보스 몸의 빛 (VISUALS.md "Boss show")
constexpr engine::Color kBossLightColor{176, 124, 232, 255};  // 보랏빛 (왕관 보석)
constexpr float kBossLightRadius = 120.0f;
constexpr float kBossLightIntensity = 0.55f;
constexpr float kRoarLightRadius = 70.0f;      // 포효하면 이만큼 넓어지고
constexpr float kRoarLightIntensity = 0.45f;   // 이만큼 밝아져요
constexpr float kWindupLightIntensity = 0.25f; // 공격 예고 중에 더 밝게
constexpr float kBossLightPulseHz = 0.4f;
constexpr float kBossLightPulseDepth = 0.25f;

// value를 target 쪽으로 speed(1초에)만큼 옮겨요
float approach(float value, float target, float step) {
    return value < target ? std::min(target, value + step) : std::max(target, value - step);
}

}  // namespace

BossShow::BossShow() : bar_(boss_bar_tuning(), 0.0f) {}

void BossShow::start_fight(const Monster& boss) {
    const auto& data = boss.data();
    name_ = data.name;
    epithet_ = data.boss ? data.boss->epithet : std::string{};
    music_ = data.boss ? data.boss->music : std::string{};
    roar_sfx_ = data.boss ? data.boss->roar_sfx : std::string{};
    enrage_mark_ = data.enrage ? data.enrage->below_hp : 0.0f;
    fighting_ = true;
    bar_shown_ = false;  // 바는 등장 장면이 끝나면
    bar_alpha_ = 0.0f;
    bar_ = DelayedBar(boss_bar_tuning(), 0.0f);  // 빈 바에서 차올라요
    quiet_left_ = 0.0f;
    intro_.start();
    was_intro_ = true;
}

void BossShow::end_fight(bool won) {
    if (!fighting_) return;
    fighting_ = false;
    if (won) {
        flash_ = 1.0f;               // 하얀 번쩍임
        quiet_left_ = kQuietSeconds;  // 보스 곡을 끄고 잠깐 조용히
    }
    // 바는 서 있다가(꼬리가 0까지 줄어드는 걸 보여 주고) 사라져요: bar_shown_은 update에서 끕니다
}

void BossShow::update(float dt_seconds, const Monster* boss) {
    const float dt = std::max(0.0f, dt_seconds);
    intro_.update(dt);
    if (was_intro_ && !intro_.playing()) bar_shown_ = fighting_;  // 등장 장면이 끝났어요: 바 등장
    was_intro_ = intro_.playing();
    if (boss != nullptr && boss->max_hp() > 0) {
        bar_.set(static_cast<float>(boss->hp()) / static_cast<float>(boss->max_hp()));
        enraged_ = boss->enraged();
    }
    if (bar_shown_) bar_.update(dt);
    // 싸움이 끝났으면 꼬리가 다 따라온 뒤(또는 주인공이 쓰러졌으면 바로) 사라져요
    if (!fighting_ && bar_shown_ && (bar_.trail() <= bar_.value() + 0.001f || bar_.value() > 0.0f)) bar_shown_ = false;
    bar_alpha_ = approach(bar_alpha_, bar_shown_ ? 1.0f : 0.0f, dt * (bar_shown_ ? kBarFadeIn : kBarFadeOut));
    flash_ = std::max(0.0f, flash_ - dt * kFlashFade);
    quiet_left_ = std::max(0.0f, quiet_left_ - dt);
}

std::string BossShow::music(std::string_view map_music) const {
    if (fighting_ && !music_.empty()) return music_;  // 싸우는 동안 보스 곡
    if (quiet_left_ > 0.0f) return {};                // 이긴 직후 잠깐 정적
    return std::string(map_music);
}

BossHud BossShow::hud() const {
    BossHud hud;
    hud.name = name_;
    hud.epithet = epithet_;
    hud.bar = bar_.value();
    hud.trail = bar_.trail();
    hud.bar_alpha = bar_alpha_;
    hud.enrage_mark = enrage_mark_;
    hud.enraged = enraged_;
    hud.letterbox = intro_.letterbox();
    hud.title = intro_.title();
    hud.flash = flash_ * std::clamp(flash_strength_, 0.0f, 1.0f);
    return hud;
}

std::optional<engine::Light> BossShow::light(const Monster* boss, engine::Vec2 body) const {
    if (!fighting_ || boss == nullptr || boss->defeated() || boss->gone()) return std::nullopt;
    const float roar = intro_.roar();
    engine::Light light;
    light.position = body;
    light.color = kBossLightColor;
    light.radius = kBossLightRadius + kRoarLightRadius * roar;
    float intensity = kBossLightIntensity + kRoarLightIntensity * roar;
    if (boss->state() == MonsterState::Windup) intensity += kWindupLightIntensity;  // 공격 예고: 더 밝게
    light.intensity = std::min(1.0f, intensity);
    light.pulse_frequency = kBossLightPulseHz;
    light.pulse_depth = kBossLightPulseDepth;
    return light;
}

}  // namespace wind::game
