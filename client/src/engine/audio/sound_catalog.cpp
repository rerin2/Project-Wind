// 이 파일은 무엇을 하나요?
// 소리 목록에서 id로 줄을 찾아요. 목록이 작아서(최대 수백 줄) 처음부터 차례로 봐요.

#include "engine/audio/sound_catalog.hpp"

namespace wind::engine {
namespace {

// 목록에서 id가 같은 첫 줄 번호
template <typename Def>
std::optional<std::size_t> find_id(const std::vector<Def>& list, std::string_view id) {
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (list[i].id == id) return i;
    }
    return std::nullopt;
}

}  // namespace

std::optional<std::size_t> SoundCatalog::find_sound(std::string_view id) const { return find_id(sounds, id); }

std::optional<std::size_t> SoundCatalog::find_music(std::string_view id) const { return find_id(music, id); }

}  // namespace wind::engine
