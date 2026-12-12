#pragma once

// 이 파일은 무엇을 하나요?
// 게임이 아는 모든 효과음·음악 목록이에요. (17c) id로 몇 번째 줄인지 찾아 줘요.
// 읽고 검사하는 일은 sound_catalog_loader가 해요.

#include "engine/audio/sound_def.hpp"

#include <cstddef>
#include <optional>
#include <string_view>
#include <vector>

namespace wind::engine {

struct SoundCatalog {
    std::vector<SoundDef> sounds;
    std::vector<MusicDef> music;

    // id로 효과음·음악 줄 번호를 찾아요 (없으면 nullopt)
    [[nodiscard]] std::optional<std::size_t> find_sound(std::string_view id) const;
    [[nodiscard]] std::optional<std::size_t> find_music(std::string_view id) const;
};

}  // namespace wind::engine
