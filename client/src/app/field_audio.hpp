#pragma once

// 이 파일은 무엇을 하나요?
// 필드의 소리를 실제로 내는 앱 쪽 담당이에요. (17d)
// - 필드(game 층)가 모아 둔 소리 id를 화면 한 장마다 꺼내 소리 담당(SdlAudio)에게 넘겨요.
// - 지금 맵의 음악 id가 바뀌면(맵을 옮겼거나 처음 들어왔을 때) 교차 페이드해요. 맵에 음악이 없으면 서서히 꺼요.

#include <optional>
#include <string>

namespace wind::engine {
class SdlAudio;
}

namespace wind::game {
class FieldState;
}

namespace wind::client {

class FieldAudio {
public:
    explicit FieldAudio(engine::SdlAudio& audio);

    // 화면 한 장마다 (필드 frame_update와 맵 옮기기 뒤)
    void update(game::FieldState& field);

private:
    engine::SdlAudio& audio_;
    std::optional<std::string> music_;  // 마지막으로 고른 맵 음악 (처음엔 없음: 첫 장에 바로 골라요)
};

}  // namespace wind::client
