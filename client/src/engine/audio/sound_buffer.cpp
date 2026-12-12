// 이 파일은 무엇을 하나요?
// WAV 파일을 SDL로 읽어 소리 판을 만드는 곳이에요. (SDL 층)

#include "engine/audio/sound_buffer.hpp"

#include <SDL3/SDL.h>

#include <system_error>

namespace wind::engine {

void SoundBuffer::Free::operator()(std::uint8_t* data) const { SDL_free(data); }

std::optional<SoundBuffer> SoundBuffer::load(const std::filesystem::path& file, std::string& error) {
    // 1) 크기 상한: 아주 큰 파일을 통째로 기억에 올리지 않게 먼저 봐요
    std::error_code code;
    const auto size = std::filesystem::file_size(file, code);
    if (code) {
        error = "cannot read file size: " + code.message();
        return std::nullopt;
    }
    if (size > kMaxSoundFileBytes) {
        error = "file is larger than 64 MB";
        return std::nullopt;
    }
    // 2) SDL로 읽기 (WAV 머리말 검사도 SDL이 해요). 경로는 UTF-8로 (한국어 폴더도 괜찮게)
    const auto utf8 = file.u8string();
    SDL_AudioSpec spec{};
    Uint8* data = nullptr;
    Uint32 bytes = 0;
    if (!SDL_LoadWAV(reinterpret_cast<const char*>(utf8.c_str()), &spec, &data, &bytes)) {
        error = SDL_GetError();
        return std::nullopt;
    }
    SoundBuffer buffer;
    buffer.data_.reset(data);  // 여기부터는 실패해도 저절로 지워져요
    // 3) 소리가 하나도 없거나 모양이 이상하면 쓰지 않아요
    const int frame_bytes = SDL_AUDIO_FRAMESIZE(spec);  // 한 순간(모든 채널)의 바이트 수
    if (frame_bytes <= 0 || spec.freq <= 0 || bytes < static_cast<Uint32>(frame_bytes)) {
        error = "the file has no sound";
        return std::nullopt;
    }
    buffer.bytes_ = bytes - bytes % static_cast<Uint32>(frame_bytes);  // 반쪽 순간은 버려요
    buffer.format_ = {static_cast<int>(spec.format), spec.channels, spec.freq};
    buffer.seconds_ = static_cast<float>(buffer.bytes_ / static_cast<Uint32>(frame_bytes)) / static_cast<float>(spec.freq);
    return buffer;
}

}  // namespace wind::engine
