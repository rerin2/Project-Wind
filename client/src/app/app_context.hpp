#pragma once

// 이 파일은 무엇을 하나요?
// 타이틀 화면과 필드 화면이 함께 빌려 쓰는 "앱 준비물" 주소록이에요. (17a)
// 창·그림 관리자·UI 화가·키 버튼표·소리·사진 찍기·그린 장 수는 게임을 켜서 끌 때까지 하나씩이고,
// 타이틀 ⇄ 필드를 오가도 그대로예요. 모두 ClientApp이 만들고 가져요(여기는 빌려 쓰는 참조만).

#include <cstdint>
#include <string_view>

namespace wind::engine {
class SdlPlatform;
class ResourceManager;
class UiPainter;
class FramePacer;
class SdlAudio;
}  // namespace wind::engine

namespace wind::game {
class InputBindings;
}

namespace wind::client {

struct ClientOptions;
class FrameShots;
class SettingsKeeper;

// 플레이어 캐릭터 그림 설명서 위치 (콘텐츠 폴더 기준). 필드와 타이틀 배경(맵 준비물 읽기)이 같이 써요
inline constexpr std::string_view kPlayerSheet = "sprites/test_hero.json";

struct AppContext {
    const ClientOptions& options;
    engine::SdlPlatform& platform;
    engine::ResourceManager& resources;
    engine::UiPainter& painter;
    game::InputBindings& bindings;  // 키 버튼표 (설정에서 키를 바꾸면 SettingsKeeper가 새로 채워요, 17b)
    SettingsKeeper& settings;       // 설정 파일·적용 (17b)
    engine::FramePacer& pacer;      // 프레임 제한 (17b)
    engine::SdlAudio& audio;        // 효과음·음악 (17c)
    FrameShots& shots;
    std::uint64_t& frames;  // 지금까지 그린 화면 장수 (--press·--screenshot-at 번호가 이어져요)
};

}  // namespace wind::client
