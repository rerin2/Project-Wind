// 이 파일은 무엇을 하나요?
// 월드 깃발 세우기·찾기·저장용 목록 (world_flags.hpp 설명 참고).

#include "game/world/world_flags.hpp"

#include "wind/log.hpp"
#include "wind/save/save_fields.hpp"

namespace wind::game {

bool WorldFlags::raise(std::string_view id) {
    if (id.empty() || id.size() > save::kMaxIdLength) {  // 저장 파일이 못 읽는 id
        log::warn("World flag '{}' not raised: id must be 1-{} bytes", id, save::kMaxIdLength);
        return false;
    }
    if (has(id)) return false;                    // 이미 서 있어요
    if (flags_.size() >= save::kMaxWorldFlags) {  // 저장 파일 상한
        log::warn("World flag '{}' not raised: already {} flags", id, flags_.size());
        return false;
    }
    flags_.emplace(id);
    return true;
}

bool WorldFlags::has(std::string_view id) const {
    return flags_.find(id) != flags_.end();
}

std::vector<std::string> WorldFlags::ids() const {
    return {flags_.begin(), flags_.end()};  // set이라 이미 이름 순서예요
}

void WorldFlags::restore(const std::vector<std::string>& ids) {
    flags_.clear();
    for (const auto& id : ids) (void)raise(id);  // 같은 규칙으로 하나씩 (어긋나면 로그만 남기고 빼요)
}

std::string WorldFlags::boss_flag(std::string_view map_id, std::string_view boss_id) {
    return "boss:" + std::string(map_id) + "/" + std::string(boss_id);
}

}  // namespace wind::game
