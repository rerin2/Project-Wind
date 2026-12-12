#pragma once

// 이 파일은 무엇을 하나요?
// 게임의 소리 담당이에요. (명세 5.9, 17c) SDL 오디오를 쓰는 유일한 곳이에요(SDL 층).
// - 소리 장치를 열고, 소리 목록의 WAV를 모두 미리 읽어 둬요.
// - 효과음: 칸(SDL 오디오 스트림) 16개. 어느 칸에서 어떤 음높이로 낼지는 VoicePool이 정해요.
// - 음악: 덱(스트림) 2개로 교차 페이드. 언제 얼마나 크게는 MusicFader가 정해요. 곡이 끝나면 이어 붙여 반복해요.
// - 볼륨: 전체·음악·효과음 (AudioVolumes). 효과음은 다음에 내는 소리부터, 음악은 바로 바뀌어요.
// 칸·덱 스트림은 모두 장치에 묶여 있어서 SDL이 알아서 섞어 줘요(우리가 섞는 계산은 크기·음높이뿐).
// 장치를 못 열거나 파일이 틀려도 게임은 소리 없이 계속돼요(명세 5.9). 이유는 로그에 남아요.

#include "engine/audio/audio_volumes.hpp"
#include "engine/audio/music_fader.hpp"
#include "engine/audio/sound_buffer.hpp"
#include "engine/audio/sound_catalog.hpp"
#include "engine/audio/voice_pool.hpp"

#include <array>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

struct SDL_AudioStream;

namespace wind::engine {

class SdlAudio {
public:
    static constexpr std::size_t kVoices = 16;  // 효과음 동시에 최대 16개

    SdlAudio();
    ~SdlAudio();
    SdlAudio(const SdlAudio&) = delete;
    SdlAudio& operator=(const SdlAudio&) = delete;

    // 장치를 열고 목록의 파일을 모두 읽어요. 장치를 못 열면 false (게임은 소리 없이 계속)
    // 파일 하나가 틀리면 그 소리만 빠져요.
    bool open(const std::filesystem::path& content_root, SoundCatalog catalog);
    [[nodiscard]] bool is_open() const { return device_ != 0; }

    // 효과음 하나 내기 (모르는 id는 처음 한 번만 로그)
    void play(std::string_view id);
    // 음악 바꾸기 (fade_seconds 동안 교차 페이드, 같은 곡이면 그대로)
    void play_music(std::string_view id, float fade_seconds);
    // 음악 끄기 (작아지며)
    void stop_music(float fade_seconds);
    void set_volumes(const AudioVolumes& volumes);
    // 화면 한 장마다: 칸 시계, 음악 페이드·이어 붙이기·크기
    void update(float dt_seconds);

    // 지금까지 낸 효과음 수 (확인·로그용)
    [[nodiscard]] std::uint64_t played() const { return played_; }

private:
    struct StreamFree {
        void operator()(SDL_AudioStream* stream) const;
    };
    using Stream = std::unique_ptr<SDL_AudioStream, StreamFree>;

    // 목록의 파일을 읽어요 (실패한 칸은 빈 채로)
    template <typename Def>
    std::vector<std::optional<SoundBuffer>> load_all(const std::filesystem::path& root, const std::vector<Def>& defs,
                                                     const char* kind);
    // 모르는 id 경고는 처음 한 번만
    void warn_once(std::string_view kind, std::string_view id);
    // 음악 덱: 새 곡이면 처음부터, 곡이 거의 끝나면 이어 붙이기, 크기 맞추기
    void update_decks();
    void close();

    SoundCatalog catalog_;
    std::vector<std::optional<SoundBuffer>> sounds_;  // catalog_.sounds와 같은 순서
    std::vector<std::optional<SoundBuffer>> music_;   // catalog_.music과 같은 순서
    std::vector<Stream> voices_;
    std::array<Stream, MusicFader::kDecks> decks_;
    std::array<std::uint32_t, MusicFader::kDecks> deck_generation_{};  // 덱마다 마지막으로 튼 곡 번호표
    VoicePool pool_;
    MusicFader fader_;
    AudioVolumes volumes_;
    std::uint32_t device_ = 0;  // SDL_AudioDeviceID, 0 = 닫힘
    bool subsystem_ = false;    // SDL 오디오를 켰나 (끝낼 때 끄기)
    std::uint64_t played_ = 0;
    std::set<std::string> warned_;
};

}  // namespace wind::engine
