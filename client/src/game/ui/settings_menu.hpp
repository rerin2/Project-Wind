#pragma once

// 이 파일은 무엇을 하나요?
// 설정 화면의 생각하는 부분이에요. (명세 13.3, 17b) 그리기는 app 층(SettingsView)이 해요.
// - "적용된 설정"과 "고치는 중 설정" 두 벌을 들고 있어요. ←/→는 고치는 중 설정만 바꿔요.
// - "적용"을 고르면 고치는 중 설정이 적용된 설정이 되고 Apply를 돌려줘요(앱이 화면·키에 반영하고 파일에 써요).
//   적용한 뒤에도 화면은 열린 채예요.
// - "취소"나 Esc: 바꾼 것이 없으면 바로 닫고(Close), 있으면 "버릴까요?" 확인(Enter 버리기 · Esc 돌아가기).
// - "기본값으로": 고치는 중 설정만 기본값으로 (적용은 따로).
// - 창 배율은 전체 화면일 때 고를 수 없어요(흐림). 배율 상한은 모니터가 정해요(앱이 알려 줌).
//
//   첫 화면 ──키 설정──▶ 키 설정 표 (KeyBindingSheet) ──Esc──▶ 첫 화면
//      └──취소/Esc(바꾼 것 있음)──▶ 버릴까요? ──Enter──▶ 닫기 / ──Esc──▶ 첫 화면

#include "engine/input/input_state.hpp"
#include "engine/ui/focus_list.hpp"
#include "game/settings/game_settings.hpp"
#include "game/ui/key_binding_sheet.hpp"
#include "game/ui/settings_input.hpp"

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace wind::game {

class SettingsMenu {
public:
    enum class Row : std::uint8_t {
        WindowMode,
        WindowScale,
        VSync,
        FrameLimit,
        Shake,
        Flash,
        MasterVolume,
        MusicVolume,
        EffectsVolume,
        Keys,
        Defaults,
        Apply,
        Cancel,
    };
    static constexpr std::size_t kRowCount = 13;
    enum class Page : std::uint8_t { Main, Keys, ConfirmDiscard };
    enum class Result : std::uint8_t { None, Apply, Close };

    // current: 지금 적용된 설정, max_scale: 모니터에 맞는 최대 창 배율 (1 이상)
    SettingsMenu(const GameSettings& current, int max_scale);

    // 입력 하나 처리 (키를 기다리는 중이면 무시해요: capture를 써요)
    Result handle(SettingsInput input);
    // 키 설정 표가 누를 키를 기다리는 중인가요? (앱이 그때만 아무 키나 넘겨요)
    [[nodiscard]] bool waiting_for_key() const { return page_ == Page::Keys && sheet_.waiting(); }
    // 기다리는 중에 누른 키
    void capture(engine::Key key);

    [[nodiscard]] Page page() const { return page_; }
    [[nodiscard]] Row current() const { return static_cast<Row>(focus_.current()); }
    [[nodiscard]] bool enabled(Row row) const { return focus_.enabled(static_cast<std::size_t>(row)); }
    [[nodiscard]] const GameSettings& draft() const { return draft_; }
    [[nodiscard]] const GameSettings& applied() const { return applied_; }
    // 적용하지 않은 변경이 있나요?
    [[nodiscard]] bool changed() const { return !(draft_ == applied_); }
    [[nodiscard]] int max_scale() const { return max_scale_; }
    [[nodiscard]] const KeyBindingSheet& sheet() const { return sheet_; }
    // 적용한 횟수 (늘면 화면이 "적용했어요"를 잠깐 보여 줘요)
    [[nodiscard]] int applied_count() const { return applied_count_; }

    // 줄 이름 ("창 모드" 등)
    [[nodiscard]] static std::string_view label(Row row);
    // 값 줄인가요? (←/→로 바꾸는 줄)
    [[nodiscard]] static bool is_value_row(Row row);

private:
    Result handle_main(SettingsInput input);
    // 값 줄에서 ←(-1) / →(+1)
    void change(Row row, int step);
    // 취소·Esc: 바꾼 것이 있으면 확인, 없으면 닫기
    Result leave();
    // 전체 화면이면 창 배율을 끄고, 아니면 켜요
    void refresh_enabled();

    GameSettings applied_;
    GameSettings draft_;
    int max_scale_ = 1;
    engine::FocusList focus_{kRowCount};
    KeyBindingSheet sheet_;
    Page page_ = Page::Main;
    int applied_count_ = 0;
};

}  // namespace wind::game
