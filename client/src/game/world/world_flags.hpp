#pragma once

// 이 파일은 무엇을 하나요?
// 월드 깃발: "이 일은 이미 일어났어요"를 적어 두는 이름표 모음이에요. (명세 15장 "월드 깃발", 19b)
// - 19b에서는 쓰러뜨린 보스를 적어요 ("boss:<맵 id>/<보스 맵 안 id>"). 보스는 다시 나타나지 않아요 (명세 9.5).
// - 필드 밖(FieldPlay)에 하나만 있어서, 맵을 옮기거나 쉬거나 부활해도 남아요. 저장 파일의 world_flags와 짝이에요.
// - 저장 파일 규칙(id 1~64바이트, 4096개까지)을 지켜요: 어긋나는 깃발은 세우지 않아요.
//   (어긋난 깃발이 저장되면 다음에 저장을 못 읽어요)
// 게임 규칙이라 SDL을 몰라요.

#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace wind::game {

class WorldFlags {
public:
    // 깃발을 세워요. 새로 세웠으면 true, 이미 있거나 규칙에 어긋나면(빈 id·너무 김·너무 많음) false
    bool raise(std::string_view id);
    // 이 깃발이 서 있나요?
    [[nodiscard]] bool has(std::string_view id) const;
    // 서 있는 깃발 모두 (이름 순서, 저장용)
    [[nodiscard]] std::vector<std::string> ids() const;
    // 저장에서 되살려요: 지금 깃발을 모두 지우고 ids로 바꿔요 (규칙에 어긋나는 id는 빼요)
    void restore(const std::vector<std::string>& ids);

    // 보스를 쓰러뜨렸다는 깃발 이름 (예: "boss:cave/cave_queen")
    [[nodiscard]] static std::string boss_flag(std::string_view map_id, std::string_view boss_id);

private:
    std::set<std::string, std::less<>> flags_;
};

}  // namespace wind::game
