// 이 파일은 무엇을 하나요?
// 화면 사진 찍기의 실제 동작이에요 (frame_shots.hpp 설명 참고).

#include "app/frame_shots.hpp"

#include "app/client_options.hpp"
#include "app/screenshot_name.hpp"
#include "engine/platform/sdl_platform.hpp"
#include "engine/render/renderer.hpp"

#include "wind/log.hpp"

#include <algorithm>

namespace wind::client {
namespace {

// 사진 폴더 정하기: --screenshot-dir가 있으면 그곳, 없으면 사용자 자료 폴더 안의 screenshots.
// 둘 다 없으면(자료 폴더를 못 찾음) 사진을 찍지 않아요.
std::optional<std::filesystem::path> resolve_folder(const ClientOptions& options) {
    if (!options.screenshot_dir.empty()) return options.screenshot_dir;
    const auto user_dir = engine::SdlPlatform::user_data_dir();
    if (user_dir.empty()) return std::nullopt;
    return user_dir / "screenshots";
}

}  // namespace

FrameShots::FrameShots(const ClientOptions& options)
    : folder_(resolve_folder(options)), timed_(options.screenshot_at) {}

bool FrameShots::request(engine::Renderer& renderer, bool key_pressed, std::uint64_t frame_number) {
    const bool timed = std::ranges::find(timed_, frame_number) != timed_.end();
    if (!key_pressed && !timed) return false;
    if (!folder_) {
        log::warn("Screenshot skipped: no screenshot folder is available");
        return false;
    }
    renderer.request_screenshot(*folder_ / screenshot_file_name(local_now()));
    return true;
}

void FrameShots::presented(bool shot) {
    if (shot) flash_.trigger();  // 사진은 이미 찍혔으니, 다음 화면부터 번쩍여요
}

}  // namespace wind::client
