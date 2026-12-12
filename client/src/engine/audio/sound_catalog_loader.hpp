#pragma once

// 이 파일은 무엇을 하나요?
// 소리 목록 파일(content/audio/sounds.json)을 읽고 숙제 검사를 해요. (17c, 명세 14.4)
// 파일은 믿을 수 없는 입력이라 id 모양·중복, 파일 위치(콘텐츠 폴더 안, .wav), 숫자 범위, 줄 수를 모두 봐요.
// 틀린 곳이 하나라도 있으면 목록 전체를 쓰지 않고 오류를 돌려줘요(게임은 소리 없이 계속).
// 형식은 docs/ENGINE.md "Sound catalog" 절에 있어요.

#include "engine/audio/sound_catalog.hpp"

#include "wind/content/load_result.hpp"

#include <nlohmann/json.hpp>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace wind::engine {

inline constexpr std::int64_t kSoundCatalogSchemaVersion = 1;
inline constexpr std::size_t kMaxSoundDefs = 256;  // 효과음 줄 최대
inline constexpr std::size_t kMaxMusicDefs = 64;   // 음악 줄 최대
inline constexpr int kMaxVoicesPerSound = 8;       // 같은 소리 동시 재생 최대
inline constexpr double kMaxPitchJitter = 0.25;    // 음높이 무작위 폭 최대 (±25%)

// 이미 읽어 둔 JSON을 검사해요. file은 오류 메시지에 보여 줄 파일 이름이에요.
[[nodiscard]] content::LoadResult<SoundCatalog> parse_sound_catalog(const nlohmann::json& document,
                                                                    const std::string& file);

// 콘텐츠 폴더 안의 소리 목록 파일을 읽고 검사해요.
[[nodiscard]] content::LoadResult<SoundCatalog> load_sound_catalog_file(const std::filesystem::path& content_root,
                                                                        std::string_view path);

}  // namespace wind::engine
