// 이 파일은 무엇을 하나요?
// SDL 오디오로 장치 열기, 효과음 내기, 음악 덱 돌리기를 실제로 하는 곳이에요. (SDL 층, 17c)

#include "engine/audio/sdl_audio.hpp"

#include "wind/content/content_path.hpp"
#include "wind/log.hpp"

#include <SDL3/SDL.h>

#include <utility>

namespace wind::engine {
namespace {

constexpr float kRefillSeconds = 1.0f;  // 음악이 1초보다 적게 남으면 곡을 한 번 더 이어 붙여요
constexpr int kMaxRefills = 8;          // 한 장에 이어 붙이기 최대 (아주 짧은 곡도 멈추지 않게)

// 우리 SoundFormat → SDL 모양
SDL_AudioSpec to_spec(const SoundFormat& format) {
    SDL_AudioSpec spec{};
    spec.format = static_cast<SDL_AudioFormat>(format.sdl_format);
    spec.channels = format.channels;
    spec.freq = format.frequency;
    return spec;
}

// 이 모양으로 1초는 몇 바이트?
int bytes_per_second(const SoundFormat& format) {
    const SDL_AudioSpec spec = to_spec(format);
    return SDL_AUDIO_FRAMESIZE(spec) * spec.freq;
}

}  // namespace

void SdlAudio::StreamFree::operator()(SDL_AudioStream* stream) const { SDL_DestroyAudioStream(stream); }

// 무작위 씨앗은 시계로: 켤 때마다 음높이 순서가 달라요 (보여 주기용이라 재현할 필요 없음)
SdlAudio::SdlAudio() : pool_(kVoices, static_cast<std::uint32_t>(SDL_GetPerformanceCounter())) {}

SdlAudio::~SdlAudio() {
    if (is_open()) log::info("Audio: played {} sounds", played_);
    close();
}

void SdlAudio::close() {
    voices_.clear();  // 스트림을 먼저 치우고 (장치에서 저절로 풀려요)
    for (auto& deck : decks_) deck.reset();
    if (device_ != 0) SDL_CloseAudioDevice(device_);
    device_ = 0;
    if (subsystem_) SDL_QuitSubSystem(SDL_INIT_AUDIO);
    subsystem_ = false;
}

bool SdlAudio::open(const std::filesystem::path& content_root, SoundCatalog catalog) {
    // 1) SDL 오디오 켜기, 기본 출력 장치 열기
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        log::warn("Audio off: SDL audio failed to start: {}", SDL_GetError());
        return false;
    }
    subsystem_ = true;
    device_ = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
    SDL_AudioSpec device_spec{};
    if (device_ == 0 || !SDL_GetAudioDeviceFormat(device_, &device_spec, nullptr)) {
        log::warn("Audio off: no playback device: {}", SDL_GetError());
        close();
        return false;
    }
    // 2) 효과음 칸 16개 + 음악 덱 2개를 만들어 장치에 묶어요 (묶인 스트림은 SDL이 섞어 줘요)
    auto make_stream = [&]() -> Stream {
        Stream stream(SDL_CreateAudioStream(&device_spec, &device_spec));
        if (stream && !SDL_BindAudioStream(device_, stream.get())) stream.reset();
        return stream;
    };
    for (std::size_t i = 0; i < kVoices; ++i) {
        if (auto stream = make_stream()) voices_.push_back(std::move(stream));
    }
    for (auto& deck : decks_) deck = make_stream();
    if (voices_.size() != kVoices || !decks_[0] || !decks_[1]) {
        log::warn("Audio off: could not create audio streams: {}", SDL_GetError());
        close();
        return false;
    }
    SDL_ResumeAudioDevice(device_);
    // 3) 소리 파일 읽기 (하나가 틀려도 나머지는 써요)
    catalog_ = std::move(catalog);
    sounds_ = load_all(content_root, catalog_.sounds, "sound");
    music_ = load_all(content_root, catalog_.music, "music");
    const char* name = SDL_GetAudioDeviceName(device_);
    log::info("Audio: device '{}' {} Hz, {} ch; {} sounds, {} music", name != nullptr ? name : "?", device_spec.freq,
              device_spec.channels, catalog_.sounds.size(), catalog_.music.size());
    return true;
}

template <typename Def>
std::vector<std::optional<SoundBuffer>> SdlAudio::load_all(const std::filesystem::path& root,
                                                           const std::vector<Def>& defs, const char* kind) {
    std::vector<std::optional<SoundBuffer>> buffers;
    buffers.reserve(defs.size());
    for (const Def& def : defs) {
        // 목록 검사에서 이미 확인했지만, 파일 위치는 한 번 더 콘텐츠 폴더 안으로 가둬요
        const auto file = content::resolve_content_path(root, def.file);
        std::string error = "path must stay inside the content folder";
        auto buffer = file ? SoundBuffer::load(*file, error) : std::nullopt;
        if (!buffer) log::warn("Audio: {} '{}' ({}) not loaded: {}", kind, def.id, def.file, error);
        buffers.push_back(std::move(buffer));
    }
    return buffers;
}

void SdlAudio::warn_once(std::string_view kind, std::string_view id) {
    std::string key = std::string(kind) + ":" + std::string(id);
    if (warned_.insert(key).second) log::warn("Audio: unknown {} id '{}'", kind, id);
}

void SdlAudio::play(std::string_view id) {
    if (!is_open()) return;
    const auto index = catalog_.find_sound(id);
    if (!index) {
        warn_once("sound", id);
        return;
    }
    const auto& buffer = sounds_[*index];
    if (!buffer) return;  // 읽지 못한 파일 (켤 때 로그에 남았어요)
    const SoundDef& def = catalog_.sounds[*index];
    // 1) 칸과 음높이 고르기 (규칙은 VoicePool)
    const VoicePool::Pick pick = pool_.pick(*index, buffer->seconds(), def.max_voices, def.pitch_jitter);
    SDL_AudioStream* stream = voices_[pick.voice].get();
    // 2) 그 칸을 비우고, 이 소리 모양·음높이·크기로 맞춘 뒤 소리를 넣어요
    SDL_ClearAudioStream(stream);  // 끊는 소리가 있었다면 여기서 끊겨요
    const SDL_AudioSpec spec = to_spec(buffer->format());
    SDL_SetAudioStreamFormat(stream, &spec, nullptr);           // 출력 쪽은 장치 모양 그대로
    SDL_SetAudioStreamFrequencyRatio(stream, pick.pitch);       // 1.05 = 5% 빠르고 높게
    SDL_SetAudioStreamGain(stream, effect_gain(volumes_, def.volume));
    if (!SDL_PutAudioStreamData(stream, buffer->data(), static_cast<int>(buffer->bytes()))) {
        log::warn("Audio: could not play '{}': {}", def.id, SDL_GetError());
        return;
    }
    ++played_;
    log::debug("Sound: {} (voice {}, pitch {:.3f}{})", def.id, pick.voice, pick.pitch, pick.stole ? ", cut oldest" : "");
}

void SdlAudio::play_music(std::string_view id, float fade_seconds) {
    if (!is_open()) return;
    const auto index = catalog_.find_music(id);
    if (!index) {
        warn_once("music", id);
        return;
    }
    if (fader_.current() != index) log::info("Music: {} ({:.1f} s fade)", id, fade_seconds);
    fader_.play(*index, fade_seconds);
    update_decks();  // 새 곡을 바로 시작해요 (다음 장을 기다리지 않고)
}

void SdlAudio::stop_music(float fade_seconds) {
    if (!is_open()) return;
    fader_.stop(fade_seconds);
    update_decks();
}

void SdlAudio::set_volumes(const AudioVolumes& volumes) {
    volumes_ = volumes;
    update_decks();  // 음악은 바로 새 크기로
}

void SdlAudio::update(float dt_seconds) {
    if (!is_open()) return;
    pool_.update(dt_seconds);
    fader_.update(dt_seconds);
    update_decks();
}

void SdlAudio::update_decks() {
    for (std::size_t i = 0; i < MusicFader::kDecks; ++i) {
        const MusicFader::Deck& deck = fader_.deck(i);
        SDL_AudioStream* stream = decks_[i].get();
        // 1) 덱에 새 곡이 올라왔거나 덱이 비었으면: 남은 소리를 지워요
        if (deck.generation != deck_generation_[i] || !deck.track) {
            if (deck.generation != deck_generation_[i] || SDL_GetAudioStreamQueued(stream) > 0) {
                SDL_ClearAudioStream(stream);
            }
            deck_generation_[i] = deck.generation;
            if (deck.track && music_[*deck.track]) {  // 새 곡의 모양으로 맞춰요
                const SDL_AudioSpec spec = to_spec(music_[*deck.track]->format());
                SDL_SetAudioStreamFormat(stream, &spec, nullptr);
            }
        }
        if (!deck.track || !music_[*deck.track]) continue;
        const SoundBuffer& buffer = *music_[*deck.track];
        // 2) 남은 소리가 1초보다 적으면 곡 전체를 한 번 더 이어 붙여요 (끊김 없는 반복)
        const int refill = static_cast<int>(static_cast<float>(bytes_per_second(buffer.format())) * kRefillSeconds);
        for (int n = 0; n < kMaxRefills && SDL_GetAudioStreamQueued(stream) < refill; ++n) {
            if (!SDL_PutAudioStreamData(stream, buffer.data(), static_cast<int>(buffer.bytes()))) break;
        }
        // 3) 크기: 전체 × 음악 × 곡 volume × 페이드
        SDL_SetAudioStreamGain(stream, music_gain(volumes_, catalog_.music[*deck.track].volume, fader_.gain(i)));
    }
}

}  // namespace wind::engine
