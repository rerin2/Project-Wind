#pragma once

// 이 파일은 무엇을 하나요?
// 보스 등장 장면의 시간표예요 (19c, 명세 6.8 "보스 때 줌·지점 이동"). 약 4.3초:
//   0.0~0.4  위아래 검은 띠가 들어와요
//   0.0~1.0  카메라가 주인공에서 보스 쪽으로 옮겨 가요
//   1.0~1.5  1배 → 2배 줌
//   1.5      포효! (소리·흔들림·몸 일으키기 1.2초)
//   1.8~3.5  이름 자막이 나타났다 사라져요
//   3.2~3.7  2배 → 1배,  3.4~4.2 카메라가 주인공에게 돌아와요,  3.9~4.3 검은 띠가 빠져요
// 건너뛰기(Enter·Esc)를 누르면 돌아오는 부분(3.2초)으로 바로 넘어가요.
// 숫자(0~1 정도)만 계산해서 창 없이 테스트할 수 있어요. 보여 주기 전용이에요.
// 등장 장면 동안 게임 시간은 앱이 멈춰요 (대화창이 열렸을 때와 같아요).

namespace wind::game {

struct BossIntroTuning {
    float bars_in = 0.4f;       // 검은 띠가 들어오는 시간
    float pan_in = 1.0f;        // 보스 쪽으로 옮겨 가는 시간
    float zoom_in = 0.5f;       // 1배 → 최대 줌 (pan_in 뒤에 시작)
    float max_zoom = 2.0f;      // 정수 배율 (명세 6.8)
    float roar_at = 1.5f;       // 포효하는 때
    float roar_rise = 0.15f;    // 몸을 일으키는 시간
    float roar_hold = 0.75f;    // 일으킨 채로
    float roar_fall = 0.3f;     // 내려놓는 시간
    float title_at = 1.8f;      // 이름 자막이 나타나기 시작
    float title_fade = 0.3f;    // 자막 나타나기·사라지기 시간
    float outro_at = 3.2f;      // 돌아오기 시작 (건너뛰면 여기로)
    float zoom_out = 0.5f;      // 최대 줌 → 1배
    float pan_out_delay = 0.2f; // 줌이 빠지기 시작하고 조금 뒤 카메라가 돌아와요
    float pan_out = 0.8f;       // 주인공 쪽으로 돌아가는 시간
    float bars_out = 0.4f;      // 검은 띠가 빠지는 시간
    float total = 4.3f;         // 장면 끝
};

class BossIntro {
public:
    explicit BossIntro(BossIntroTuning tuning = {});

    // 처음부터 다시 틀어요
    void start();
    // 건너뛰기: 아직 돌아오기 전이면 돌아오는 부분으로 넘어가요 (포효·자막은 안 보여요).
    // 카메라와 줌은 건너뛴 순간의 자리에서 부드럽게 돌아와요 (덜컥 튀지 않게)
    void skip();
    // 진짜 시간으로 흘러요 (게임 시간은 멈춰 있어요)
    void update(float dt_seconds);

    [[nodiscard]] bool playing() const { return playing_; }
    // 포효하는 순간에 한 번만 true (소리·흔들림을 한 번 내요)
    [[nodiscard]] bool take_roar();
    // 카메라가 보스 쪽으로 얼마나 옮겨 갔나 0(주인공)~1(보스)
    [[nodiscard]] float focus() const;
    // 줌 배율 1~max_zoom
    [[nodiscard]] float zoom() const;
    // 검은 띠가 얼마나 들어왔나 0~1
    [[nodiscard]] float letterbox() const;
    // 이름 자막 투명도 0~1
    [[nodiscard]] float title() const;
    // 보스가 몸을 일으킨 정도 0~1 (포효 자세)
    [[nodiscard]] float roar() const;

private:
    BossIntroTuning tuning_;
    float time_ = 0.0f;
    bool playing_ = false;
    bool roar_pending_ = false;  // 포효 순간을 지났지만 아직 가져가지 않았어요
    bool roared_ = false;        // 이번 장면에서 이미 포효했어요
    bool skipped_ = false;       // 건너뛰었어요: 자막을 숨기고, 아래 값에서 돌아와요
    float held_focus_ = 0.0f;    // 건너뛴 순간의 카메라 이동 정도 (거기서부터 돌아와요)
    float held_zoom_ = 1.0f;     // 건너뛴 순간의 줌 (거기서부터 1배로)

    [[nodiscard]] float focus_in() const;  // 들어가는 쪽 이동 정도 (건너뛰었으면 그 순간 값)
    [[nodiscard]] float zoom_in() const;   // 들어가는 쪽 줌 (건너뛰었으면 그 순간 값)
};

}  // namespace wind::game
