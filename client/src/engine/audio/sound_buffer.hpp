#pragma once

// 이 파일은 무엇을 하나요?
// WAV 파일 하나를 읽어 기억 속에 들고 있는 "소리 판"이에요. (명세 5.9 "첫 형식은 WAV", 17c)
// SDL_LoadWAV로 읽고, 다 쓰면 저절로 지워요(RAII). SDL 헤더는 .cpp에만 넣어요.
// 파일은 믿을 수 없는 입력이라 크기 상한을 넘거나, WAV가 아니거나, 소리가 비면 읽지 않아요.

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>

namespace wind::engine {

// 소리 데이터 모양 (SDL_AudioSpec의 값을 그대로 옮긴 것. 헤더에 SDL을 넣지 않으려고 따로 둬요)
struct SoundFormat {
    int sdl_format = 0;  // SDL_AudioFormat 값 (예: 16비트 정수)
    int channels = 0;    // 1 = 모노, 2 = 스테레오
    int frequency = 0;   // 1초에 몇 번 (예: 44100)
};

inline constexpr std::uintmax_t kMaxSoundFileBytes = 64u * 1024u * 1024u;  // WAV 하나 최대 64 MB

class SoundBuffer {
public:
    // 파일을 읽어요. 실패하면 nullopt이고 error에 이유를 적어요.
    [[nodiscard]] static std::optional<SoundBuffer> load(const std::filesystem::path& file, std::string& error);

    [[nodiscard]] const std::uint8_t* data() const { return data_.get(); }
    [[nodiscard]] std::uint32_t bytes() const { return bytes_; }
    [[nodiscard]] const SoundFormat& format() const { return format_; }
    // 원래 음높이로 냈을 때 길이 (초)
    [[nodiscard]] float seconds() const { return seconds_; }

private:
    // SDL이 준 기억 공간은 SDL_free로 돌려줘야 해요
    struct Free {
        void operator()(std::uint8_t* data) const;
    };

    std::unique_ptr<std::uint8_t, Free> data_;
    std::uint32_t bytes_ = 0;
    SoundFormat format_;
    float seconds_ = 0.0f;
};

}  // namespace wind::engine
