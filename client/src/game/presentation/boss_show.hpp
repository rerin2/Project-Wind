#pragma once

// 이 파일은 무엇을 하나요?
// 보스 싸움의 연출을 한곳에서 정해요 (19c). 규칙은 바꾸지 않고 숫자만 계산해요.
// - 등장 장면 (BossIntro): 싸움이 시작되면 매번 처음부터, Enter·Esc로 건너뛰기
// - 화면 위 보스 HP 바: 등장 장면이 끝나면 차오르며 나타나고, 줄면 꼬리를 남겨요. 성나면 색이 바뀌어요
// - 음악: 싸우는 동안 보스 곡, 이기면 잠깐 조용했다가 맵 곡, 지면 바로 맵 곡
// - 이겼을 때 하얀 번쩍임
// - 보스 몸의 보랏빛 조명 (포효·예고 때 더 밝게)
// 앱은 hud()를 그리고, 필드는 줌·카메라·소리·빛을 가져가요. SDL을 몰라서 창 없이 테스트할 수 있어요.

#include "engine/core/math.hpp"
#include "engine/light/light.hpp"
#include "game/presentation/boss_intro.hpp"
#include "game/ui/delayed_bar.hpp"

#include <optional>
#include <string>
#include <string_view>

namespace wind::game {

class Monster;

// 앱이 그릴 보스 화면 정보 (모두 0이면 아무것도 안 그려요)
struct BossHud {
    std::string name;            // 보스 이름 (바 위, 등장 자막)
    std::string epithet;         // 등장 자막의 작은 글씨 (비면 없음)
    float bar = 0.0f;            // HP 바 길이 0~1
    float trail = 0.0f;          // 방금 줄어든 꼬리 끝 0~1
    float bar_alpha = 0.0f;      // 바 투명도 0~1
    float enrage_mark = 0.0f;    // 성나는 HP 자리 0~1 (0이면 눈금 없음)
    bool enraged = false;        // 성났나 (바 색이 바뀌어요)
    float letterbox = 0.0f;      // 위아래 검은 띠 0~1
    float title = 0.0f;          // 등장 자막 투명도 0~1
    float flash = 0.0f;          // 하얀 번쩍임 0~1 (번쩍임 설정을 곱한 값)
};

class BossShow {
public:
    BossShow();

    // 안개 문이 닫혀 싸움이 시작됐어요: 등장 장면을 처음부터 틀고, 바·음악을 이 보스로 맞춰요
    void start_fight(const Monster& boss);
    // 싸움이 끝났어요. won: 보스가 쓰러졌나 (아니면 주인공이 쓰러짐)
    void end_fight(bool won);
    // 등장 장면 건너뛰기 (Enter·Esc)
    void skip_intro() { intro_.skip(); }
    // 번쩍임 세기 (접근성). 하얀 화면에 곱해요
    void set_flash_strength(float strength) { flash_strength_ = strength; }
    // 화면 한 장마다 (진짜 시간): 등장 장면, 바, 번쩍임, 조용한 시간을 흘려요. boss: 지금 보스 (없으면 nullptr)
    void update(float dt_seconds, const Monster* boss);

    [[nodiscard]] bool intro_playing() const { return intro_.playing(); }
    [[nodiscard]] bool fighting() const { return fighting_; }
    // 포효하는 순간에 한 번 true (필드가 소리·흔들림을 내요)
    [[nodiscard]] bool take_roar() { return intro_.take_roar(); }
    [[nodiscard]] const std::string& roar_sfx() const { return roar_sfx_; }
    // 카메라가 보스 쪽으로 옮겨 간 정도 0~1, 줌 1~2, 포효 자세 0~1
    [[nodiscard]] float focus() const { return intro_.focus(); }
    [[nodiscard]] float zoom() const { return intro_.zoom(); }
    [[nodiscard]] float roar() const { return intro_.roar(); }
    // 지금 틀 음악 id: 싸우는 중이면 보스 곡, 이긴 뒤 잠깐은 조용(빈 글자), 그 밖에는 map_music
    [[nodiscard]] std::string music(std::string_view map_music) const;
    [[nodiscard]] BossHud hud() const;
    // 보스 몸의 빛 (싸우는 중이고 보스가 서 있을 때만). body: 보스 몸 가운데 (맵 위)
    [[nodiscard]] std::optional<engine::Light> light(const Monster* boss, engine::Vec2 body) const;

private:
    BossIntro intro_;
    DelayedBar bar_;
    bool fighting_ = false;
    bool was_intro_ = false;       // 지난 장에 등장 장면 중이었나 (끝난 순간 바를 채우기 시작해요)
    float bar_alpha_ = 0.0f;       // 바 투명도 (나타나기·사라지기)
    bool bar_shown_ = false;       // 바를 보여 줄 때인가 (등장 장면 뒤 ~ 싸움 끝)
    float flash_ = 0.0f;           // 하얀 번쩍임 (1에서 줄어요)
    float flash_strength_ = 1.0f;  // 번쩍임 세기 (접근성)
    float quiet_left_ = 0.0f;      // 이긴 뒤 조용히 있을 남은 시간 (초)
    std::string name_;             // 보스 이름
    std::string epithet_;          // 등장 자막 작은 글씨
    std::string music_;            // 보스 곡 id (비면 맵 곡 그대로)
    std::string roar_sfx_;         // 포효 소리 id
    float enrage_mark_ = 0.0f;     // 성나는 HP 자리 (없으면 0)
    bool enraged_ = false;
};

}  // namespace wind::game
