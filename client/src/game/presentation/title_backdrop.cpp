// 이 파일은 무엇을 하나요?
// 타이틀 배경의 실제 동작이에요 (title_backdrop.hpp 설명 참고).

#include "game/presentation/title_backdrop.hpp"

#include "engine/fx/particle_drawing.hpp"
#include "engine/map/coordinates.hpp"
#include "engine/map/tilemap_renderer.hpp"
#include "engine/render/renderer.hpp"
#include "engine/resources/resource_manager.hpp"
#include "game/states/field_assets.hpp"

#include "wind/log.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace wind::game {
namespace {

constexpr std::size_t kGroundFxCapacity = 256;   // 땅 효과 (빗물 튀김)
constexpr std::size_t kAirFxCapacity = 2000;     // 공중 효과 (꽃잎·반딧불·빗줄기)
constexpr std::uint32_t kFxSeed = 20261207;      // 연출 주사위 씨앗 (고정: 켤 때마다 같은 모습)
constexpr std::uint32_t kWeatherSeed = 17;       // 날씨 주사위 (맑음으로 시작해서 거의 안 바뀌어요)
constexpr std::string_view kWeather = "clear";   // 타이틀은 맑은 날로 시작

}  // namespace

std::unique_ptr<TitleBackdrop> TitleBackdrop::create(engine::ResourceManager& resources, engine::Renderer& renderer,
                                                     std::string_view map_path, std::string_view sheet_path,
                                                     engine::Vec2 viewport) {
    // 필드와 같은 준비물 읽기를 써요 (몬스터·허수아비도 읽히지만 그리지 않아요)
    auto assets = load_field_assets(resources.content_root(), map_path, sheet_path, "default", 0);
    if (!assets) {
        log::error("Title backdrop map '{}' could not be loaded; the title uses a plain background", map_path);
        return nullptr;
    }
    const auto tileset = resources.texture(assets->map.tileset.image);
    const engine::Vec2 focus = engine::tile_feet(assets->spawn_tile, assets->map.map.tile_size);
    return std::unique_ptr<TitleBackdrop>(new TitleBackdrop(renderer, std::move(assets->map), tileset,
                                                            std::move(assets->effects), std::move(assets->day_cycle),
                                                            std::move(assets->weather), viewport, focus));
}

TitleBackdrop::TitleBackdrop(engine::Renderer& renderer, content::LoadedMap map, engine::TextureHandle tileset,
                             FieldEffects effects, std::optional<world::DayCycle> day_cycle,
                             std::optional<world::WeatherTable> weather, engine::Vec2 viewport, engine::Vec2 focus)
    : map_(std::move(map)),
      tileset_texture_(tileset),
      textures_(renderer),
      effects_(std::move(effects)),
      focus_(focus),
      fx_random_(kFxSeed),
      ground_fx_(kGroundFxCapacity),
      air_fx_(kAirFxCapacity),
      lighting_(map_.map.ambience, map_.map.tile_size, effects_.light_fx, 0, focus),
      atmosphere_(std::move(day_cycle), std::move(weather), effects_.weather_fx, effects_.night, kWeatherSeed,
                  kWeather) {
    const float tile = static_cast<float>(map_.map.tile_size);
    camera_.set_viewport(viewport);
    camera_.set_world_bounds({0.0f, 0.0f, static_cast<float>(map_.map.width) * tile,
                              static_cast<float>(map_.map.height) * tile});
    camera_.center_on(pan_center());
    for (const auto& effect : effects_.ambient) ambient_.add(effect);  // 꽃잎·반딧불
    lighting_frame_ = &no_lighting_;
}

TitleBackdrop::~TitleBackdrop() = default;

float TitleBackdrop::hour() const {
    return std::fmod(kStartHour + seconds_ * 24.0f / kSecondsPerDay, 24.0f);
}

// 카메라 가운데: 가로는 사인 곡선으로 좌우를 오가요(양 끝에서 저절로 느려져 부드러워요). 세로는 등장 자리 높이
engine::Vec2 TitleBackdrop::pan_center() const {
    const float tile = static_cast<float>(map_.map.tile_size);
    const float map_w = static_cast<float>(map_.map.width) * tile;
    const float half_view = camera_.viewport().x * 0.5f;
    const float margin = kPanMarginTiles * tile;
    const float left = half_view + margin;               // 가장 왼쪽 가운데
    const float right = std::max(left, map_w - half_view - margin);  // 가장 오른쪽 가운데 (맵이 좁으면 left)
    const float phase = std::sin(seconds_ * 2.0f * std::numbers::pi_v<float> / kPanSeconds);  // -1 ~ 1
    return {(left + right) * 0.5f + (right - left) * 0.5f * phase, focus_.y};
}

void TitleBackdrop::update(float dt_seconds) {
    const float dt = std::max(dt_seconds, 0.0f);
    seconds_ += dt;
    camera_.center_on(pan_center());  // 바깥 범위는 카메라가 잘라요
    const auto view = camera_.view_rect();
    ground_fx_.update(dt);
    ambient_.update(dt, view, fx_random_, air_fx_);
    atmosphere_.update(dt, hour(), view, fx_random_, air_fx_, ground_fx_);
    lighting_.set_conditions(atmosphere_.conditions().ambient, atmosphere_.conditions().night);
    lighting_.update(dt, camera_.center(), fx_random_, air_fx_);  // 주인공 대신 화면 가운데
    air_fx_.update(dt);
}

void TitleBackdrop::render(engine::RenderQueue& queue) {
    (void)engine::queue_tilemap(map_.map, map_.tileset, tileset_texture_, camera_, seconds_, queue);
    engine::queue_particles(ground_fx_, camera_, textures_.particles(), engine::DrawLayer::YSorted, queue);
    engine::queue_particles(air_fx_, camera_, textures_.particles(), engine::DrawLayer::WorldFx, queue,
                            engine::DrawLayer::Glow);
    atmosphere_.queue(camera_, textures_.light(), queue);
    lighting_frame_ = &lighting_.build(camera_, textures_.light());
}

}  // namespace wind::game
