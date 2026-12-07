#pragma once

// 이 파일은 무엇을 하나요?
// 화면 사진(스크린샷) 찍기를 맡아요. 타이틀 화면과 필드 화면이 같이 써요. (17a에서 ClientApp에서 뗐어요)
// - F12를 눌렀거나 --screenshot-at 장 번호가 되면 이번 화면을 파일로 저장해요.
// - 폴더: --screenshot-dir, 없으면 %APPDATA%\ProjectWIND\screenshots (둘 다 없으면 찍지 않아요)
// - 찍은 다음 화면부터 하얀 "찰칵" 번쩍임을 보여 줘요.

#include "app/screenshot_flash.hpp"

#include <cstdint>
#include <filesystem>
#include <optional>
#include <vector>

namespace wind::engine {
class Renderer;
}

namespace wind::client {

struct ClientOptions;

class FrameShots {
public:
    explicit FrameShots(const ClientOptions& options);

    // end_frame 바로 전에: 찍을 장이면 렌더러에 사진을 부탁하고 true.
    // key_pressed: 이번 장에 F12를 눌렀나, frame_number: 지금 그리는 장 번호 (1부터)
    bool request(engine::Renderer& renderer, bool key_pressed, std::uint64_t frame_number);
    // end_frame 뒤에: 찍었으면 번쩍임을 시작해요
    void presented(bool shot);
    // 번쩍임 시계와 그리기 (맨 위에, end_frame 전에)
    void update(float dt_seconds) { flash_.update(dt_seconds); }
    void draw(engine::Renderer& renderer) const { flash_.draw(renderer); }

private:
    std::optional<std::filesystem::path> folder_;  // 사진 폴더 (없으면 못 찍어요)
    std::vector<std::uint64_t> timed_;            // --screenshot-at 장 번호들
    ScreenshotFlash flash_;
};

}  // namespace wind::client
