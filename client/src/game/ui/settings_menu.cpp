// 이 파일은 무엇을 하나요?
// 설정 화면: 줄 옮기기, 값 바꾸기, 적용·취소·기본값, 키 설정 표로 가기. (17b)

#include "game/ui/settings_menu.hpp"

#include <algorithm>
#include <array>

namespace wind::game {
namespace {

constexpr std::size_t index(SettingsMenu::Row row) {
    return static_cast<std::size_t>(row);
}

constexpr std::array<std::string_view, SettingsMenu::kRowCount> kLabels{
    "창 모드", "창 배율",  "수직 동기화", "프레임 제한", "화면 흔들림", "번쩍임",
    "전체 볼륨", "음악",   "효과음",      "키 설정",     "기본값으로",  "적용",
    "취소"};

// 0~100을 step만큼 옮기고 범위 안에 둬요
int step_percent(int value, int step) {
    return std::clamp(value + step * GameSettings::kPercentStep, 0, 100);
}

// 프레임 제한 목록에서 한 칸 옮겨요 (끝에서 멈춰요). 목록에 없는 값이면 "제한 없음"에서 시작
int step_frame_limit(int value, int step) {
    const auto it = std::ranges::find(kFrameLimits, value);
    const auto at = it == kFrameLimits.end() ? static_cast<int>(kFrameLimits.size()) - 1
                                             : static_cast<int>(it - kFrameLimits.begin());
    const int next = std::clamp(at + step, 0, static_cast<int>(kFrameLimits.size()) - 1);
    return kFrameLimits[static_cast<std::size_t>(next)];
}

}  // namespace

SettingsMenu::SettingsMenu(const GameSettings& current, int max_scale)
    : applied_(current), draft_(current), max_scale_(std::clamp(max_scale, GameSettings::kMinScale, GameSettings::kMaxScale)) {
    // 이 모니터에 안 맞는 배율이면 맞는 최대로 보여 줘요 (적용하면 그 값이 저장돼요)
    applied_.window_scale = std::clamp(applied_.window_scale, GameSettings::kMinScale, max_scale_);
    draft_.window_scale = applied_.window_scale;
    refresh_enabled();
}

SettingsMenu::Result SettingsMenu::handle(SettingsInput input) {
    switch (page_) {
        case Page::Main: return handle_main(input);
        case Page::Keys:
            if (sheet_.handle(input, draft_.keys)) page_ = Page::Main;  // Esc: 첫 화면으로
            return Result::None;
        case Page::ConfirmDiscard:
            if (input == SettingsInput::Confirm) {  // 버리기: 고치는 중 설정을 되돌리고 닫아요
                draft_ = applied_;
                refresh_enabled();
                page_ = Page::Main;
                return Result::Close;
            }
            if (input == SettingsInput::Back) page_ = Page::Main;  // 돌아가서 마저 고치기
            return Result::None;
    }
    return Result::None;
}

void SettingsMenu::capture(engine::Key key) {
    if (page_ == Page::Keys) sheet_.capture(key, draft_.keys);
}

SettingsMenu::Result SettingsMenu::handle_main(SettingsInput input) {
    const Row row = current();
    switch (input) {
        case SettingsInput::Up: focus_.move(-1); break;
        case SettingsInput::Down: focus_.move(+1); break;
        case SettingsInput::Left: change(row, -1); break;
        case SettingsInput::Right: change(row, +1); break;
        case SettingsInput::Back: return leave();
        case SettingsInput::Clear: break;
        case SettingsInput::Confirm:
            switch (row) {
                case Row::Keys:
                    sheet_.reset();
                    page_ = Page::Keys;
                    break;
                case Row::Defaults: {  // 고치는 중 설정만 기본값으로 (배율은 이 모니터에 맞게)
                    draft_ = GameSettings{};
                    draft_.window_scale = std::min(draft_.window_scale, max_scale_);
                    refresh_enabled();
                    break;
                }
                case Row::Apply:
                    applied_ = draft_;
                    ++applied_count_;
                    return Result::Apply;
                case Row::Cancel: return leave();
                default: change(row, +1); break;  // 값 줄에서 Enter = → (켜기/끄기 줄에 편해요)
            }
            break;
    }
    return Result::None;
}

void SettingsMenu::change(Row row, int step) {
    switch (row) {
        case Row::WindowMode:
            draft_.window_mode = draft_.window_mode == WindowMode::Windowed ? WindowMode::Fullscreen : WindowMode::Windowed;
            refresh_enabled();
            break;
        case Row::WindowScale:
            draft_.window_scale = std::clamp(draft_.window_scale + step, GameSettings::kMinScale, max_scale_);
            break;
        case Row::VSync: draft_.vsync = !draft_.vsync; break;
        case Row::FrameLimit: draft_.frame_limit = step_frame_limit(draft_.frame_limit, step); break;
        case Row::Shake: draft_.shake_percent = step_percent(draft_.shake_percent, step); break;
        case Row::Flash: draft_.flash_percent = step_percent(draft_.flash_percent, step); break;
        case Row::MasterVolume: draft_.master_volume = step_percent(draft_.master_volume, step); break;
        case Row::MusicVolume: draft_.music_volume = step_percent(draft_.music_volume, step); break;
        case Row::EffectsVolume: draft_.effects_volume = step_percent(draft_.effects_volume, step); break;
        case Row::Keys:
        case Row::Defaults:
        case Row::Apply:
        case Row::Cancel: break;  // 값 줄이 아니에요
    }
}

SettingsMenu::Result SettingsMenu::leave() {
    if (!changed()) return Result::Close;
    page_ = Page::ConfirmDiscard;
    return Result::None;
}

void SettingsMenu::refresh_enabled() {
    focus_.set_enabled(index(Row::WindowScale), draft_.window_mode == WindowMode::Windowed);
}

std::string_view SettingsMenu::label(Row row) {
    return kLabels[index(row)];
}

bool SettingsMenu::is_value_row(Row row) {
    return index(row) <= index(Row::EffectsVolume);
}

}  // namespace wind::game
