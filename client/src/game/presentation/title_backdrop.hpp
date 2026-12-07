#pragma once

// 이 파일은 무엇을 하나요?
// 타이틀 화면 뒤의 "살아 있는 배경"이에요. (명세 13.1, 17a, 개발자와 정함: 초원 맵을 천천히 훑기)
// 필드 화면과 같은 부품을 그대로 써요: 맵 타일(풀·물 흔들림), 분위기 파티클(꽃잎·반딧불),
// 하늘색·날씨·밤 효과(FieldAtmosphere), 조명(FieldLighting).
// 주인공·몬스터·쿠션은 없고, 카메라가 맵 위를 천천히 좌우로 오가며, 시간이 빨리 흘러 노을 → 밤 → 새벽이 돌아요.
// 연출 전용이라 게임 규칙(시뮬레이션)과 상관없어요.

#include "engine/fx/particle_pool.hpp"
#include "engine/fx/particle_random.hpp"
#include "engine/render/render_queue.hpp"
#include "engine/camera/camera2d.hpp"
#include "game/presentation/ambient_particles.hpp"
#include "game/presentation/field_atmosphere.hpp"
#include "game/presentation/field_effects.hpp"
#include "game/presentation/field_lighting.hpp"
#include "game/states/field_textures.hpp"
#include "wind/content/map_loader.hpp"

#include <memory>
#include <string_view>

namespace wind::engine {
class Renderer;
class ResourceManager;
}  // namespace wind::engine

namespace wind::game {

class TitleBackdrop {
public:
    // 배경 맵을 읽어 만들어요. 맵이 잘못됐으면 nullptr (타이틀은 바탕색만으로 계속해요)
    [[nodiscard]] static std::unique_ptr<TitleBackdrop> create(engine::ResourceManager& resources,
                                                               engine::Renderer& renderer, std::string_view map_path,
                                                               std::string_view sheet_path, engine::Vec2 viewport);
    ~TitleBackdrop();
    TitleBackdrop(const TitleBackdrop&) = delete;
    TitleBackdrop& operator=(const TitleBackdrop&) = delete;

    // 화면 한 장마다: 카메라 옮기기, 시간 흐르기, 파티클·조명
    void update(float dt_seconds);
    // 그릴 것을 목록에 넣고 조명 준비물을 만들어요
    void render(engine::RenderQueue& queue);
    // render() 다음에: 이번 화면의 조명
    [[nodiscard]] const engine::LightingFrame& lighting() const { return *lighting_frame_; }
    // 지금 배경의 게임 시각 (0~24, 시험·로그용)
    [[nodiscard]] float hour() const;

    // 연출 값 (docs/VISUALS.md "타이틀 배경")
    static constexpr float kStartHour = 17.0f;        // 노을 무렵부터
    static constexpr float kSecondsPerDay = 120.0f;   // 실제 2분에 하루 (필드는 24분)
    static constexpr float kPanSeconds = 70.0f;       // 좌우 한 번 오가는 시간
    static constexpr float kPanMarginTiles = 1.0f;    // 맵 가장자리에서 이만큼 안쪽까지만 (칸)

private:
    TitleBackdrop(engine::Renderer& renderer, content::LoadedMap map, engine::TextureHandle tileset,
                  FieldEffects effects, std::optional<world::DayCycle> day_cycle,
                  std::optional<world::WeatherTable> weather, engine::Vec2 viewport, engine::Vec2 focus);

    // seconds_에 맞는 카메라 가운데 (맵 위 픽셀)
    [[nodiscard]] engine::Vec2 pan_center() const;

    content::LoadedMap map_;
    engine::TextureHandle tileset_texture_;
    FieldTextures textures_;          // 코드로 만든 파티클·빛 그림
    FieldEffects effects_;            // 분위기·날씨·밤·빛 효과 요리법 (아래 담당들이 빌려 써요)
    engine::Camera2D camera_;
    engine::Vec2 focus_;              // 처음 볼 곳 (맵 등장 자리), 세로 위치를 여기에 맞춰요
    engine::ParticleRandom fx_random_;
    engine::ParticlePool ground_fx_;
    engine::ParticlePool air_fx_;
    AmbientParticles ambient_;
    FieldLighting lighting_;
    FieldAtmosphere atmosphere_;
    const engine::LightingFrame* lighting_frame_ = nullptr;
    engine::LightingFrame no_lighting_;
    float seconds_ = 0.0f;            // 타이틀에 온 뒤 흐른 시간
};

}  // namespace wind::game
