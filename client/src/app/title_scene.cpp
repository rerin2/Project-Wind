// 이 파일은 무엇을 하나요?
// 타이틀 화면의 화면 반복이에요 (title_scene.hpp 설명 참고).

#include "app/title_scene.hpp"

#include "app/app_context.hpp"
#include "app/client_options.hpp"
#include "app/frame_shots.hpp"
#include "app/game_start.hpp"
#include "app/name_entry_view.hpp"
#include "app/scripted_input.hpp"
#include "app/settings_panel.hpp"
#include "engine/platform/frame_pacer.hpp"
#include "app/slot_list_view.hpp"
#include "app/title_view.hpp"
#include "app/ui_sounds.hpp"
#include "engine/audio/sdl_audio.hpp"
#include "engine/fx/screen_fade.hpp"
#include "engine/input/input_state.hpp"
#include "engine/platform/sdl_platform.hpp"
#include "engine/render/render_queue.hpp"
#include "engine/resources/resource_manager.hpp"
#include "engine/ui/ui_painter.hpp"
#include "game/input/input_bindings.hpp"
#include "game/presentation/title_backdrop.hpp"
#include "game/save/slot_summary.hpp"

#include "wind/content/map_loader.hpp"
#include "wind/log.hpp"
#include "wind/save/save_slots.hpp"

#include <algorithm>
#include <chrono>
#include <map>
#include <string>

namespace wind::client {
namespace {

using Clock = std::chrono::steady_clock;

constexpr std::string_view kBackdropMap = "maps/test_meadow.json";  // 타이틀 배경 (개발자와 정함: 초원)
constexpr engine::Color kClearColor{12, 16, 24, 255};               // 배경 맵이 없을 때 바탕
constexpr double kMaxFrameSeconds = 0.25;                           // 멈췄다 돌아와도 한 번에 이만큼만
constexpr std::string_view kTitleMusic = "title";                   // 타이틀 음악 (소리 목록 id, 17c)
constexpr float kMusicFadeSeconds = 1.5f;                           // 필드에서 돌아올 때 교차 페이드

// 메뉴·슬롯 화면의 키: 방향키·WASD, Enter·E·J(확인), Esc(뒤로)
game::TitleInput menu_input(const engine::InputState& input, const game::InputBindings& bindings) {
    game::TitleInput keys;
    keys.up = bindings.pressed(game::Action::UiUp, input);
    keys.down = bindings.pressed(game::Action::UiDown, input);
    keys.confirm = bindings.pressed(game::Action::Confirm, input) || bindings.pressed(game::Action::Interact, input) ||
                   bindings.pressed(game::Action::Attack, input);
    keys.back = bindings.pressed(game::Action::Back, input);
    return keys;
}

// 이름 입력 화면의 키: 글자는 모두 이름으로 가고, Enter·Esc·Backspace만 명령이에요 (W·E·J는 글자!)
game::TitleInput name_input(const engine::InputState& input, const game::InputBindings& bindings) {
    game::TitleInput keys;
    keys.confirm = bindings.pressed(game::Action::Confirm, input);
    keys.back = bindings.pressed(game::Action::Back, input);
    keys.typed = input.typed_text();
    keys.composing = !input.composition().empty();
    keys.backspaces = input.backspaces();
    return keys;
}

// 맵 파일 → 지역 이름 ("시험 초원"). 같은 맵은 한 번만 읽고, 못 읽으면 빈 글자 (화면은 파일 이름을 보여 줘요)
class MapNames {
public:
    explicit MapNames(std::filesystem::path content_root) : root_(std::move(content_root)) {}
    std::string operator()(std::string_view map) {
        const std::string key(map);
        if (const auto it = names_.find(key); it != names_.end()) return it->second;
        auto loaded = content::load_map_file(root_, map);
        std::string name = loaded.ok() ? loaded.value->map.display_name : std::string();
        if (!loaded.ok()) log::warn("Title: cannot read the area name of '{}'", map);
        return names_.emplace(key, std::move(name)).first->second;
    }

private:
    std::filesystem::path root_;
    std::map<std::string, std::string> names_;
};

}  // namespace

game::TitleChoice TitleScene::run() {
    const ClientOptions& options = app_.options;
    engine::SdlPlatform& platform = app_.platform;
    engine::Renderer& renderer = platform.renderer();
    engine::UiPainter& painter = app_.painter;
    const game::InputBindings& bindings = app_.bindings;
    std::uint64_t& frames = app_.frames;
    const game::TitleChoice quit{game::TitleChoice::Kind::Quit, 0, {}};

    // 슬롯 세 개 요약 (읽기만 해요). 손상·새 버전도 여기서 알 수 있어요
    const save::SaveSlots slots(save_folder(options));
    const auto summaries = game::summarize_slots(slots);
    for (const auto& s : summaries) {
        log::info("Title slot {}: {}", s.slot,
                  s.state == game::SlotSummary::State::Empty     ? "empty"
                  : s.state == game::SlotSummary::State::Ready   ? "'" + s.hero_name + "' Lv " + std::to_string(s.level)
                  : s.state == game::SlotSummary::State::Damaged ? std::string("damaged")
                                                                 : std::string("newer version"));
    }
    game::TitleScreen title(summaries);
    auto backdrop = game::TitleBackdrop::create(app_.resources, renderer, kBackdropMap, kPlayerSheet,
                                                renderer.logical_size());
    MapNames map_names(app_.resources.content_root());
    SlotListView slot_view([&map_names](std::string_view map) { return map_names(map); });
    NameEntryView name_view;
    SettingsPanel settings(app_);  // 메뉴의 "설정" (17b)
    engine::RenderQueue queue;
    engine::InputState input;
    engine::ScreenFade fade_out(kFadeOutSeconds);
    std::optional<game::TitleChoice> chosen;
    float seconds = 0.0f;
    auto last_frame = Clock::now();
    app_.audio.play_music(kTitleMusic, kMusicFadeSeconds);  // 처음 켤 때는 조용한 데서 커지고, 필드에서 오면 교차

    while (true) {
        input.begin_frame();
        if (!platform.pump_events(input)) break;  // 창 닫기 = 게임 끄기
        apply_scripted_presses(options.presses, frames + 1, input);
        apply_scripted_holds(options.holds, frames + 1, input);
        apply_scripted_text(options.typed, frames + 1, input);
        if (options.max_frames && frames >= *options.max_frames) {
            log::info("Reached --max-frames {} on the title", *options.max_frames);
            break;
        }
        const auto now = Clock::now();
        const auto dt = static_cast<float>(
            std::min(std::chrono::duration<double>(now - last_frame).count(), kMaxFrameSeconds));
        last_frame = now;
        seconds += dt;

        // 0) 메뉴 소리 (17c): 고르기 전까지만. 설정은 Enter만, 이름 입력은 Enter·Esc만 소리가 나요
        if (!chosen) {
            play_ui_cue(app_.audio, input, bindings,
                        settings.is_open()  ? game::UiCueKeys::Settings
                        : title.wants_text() ? game::UiCueKeys::Typing
                                             : game::UiCueKeys::Menu);
        }
        // 1) 흐름: 고르기 전까지만 입력을 받아요 (고른 뒤에는 어두워지기만)
        //    설정 화면이 열려 있으면 키는 설정 화면만 받고, 타이틀은 시계만 돌아요 (17b)
        if (settings.is_open()) {
            (void)settings.handle_input(input);
            (void)title.update(dt, {});
        } else if (!chosen) {
            const auto keys = title.wants_text() ? name_input(input, bindings) : menu_input(input, bindings);
            chosen = title.update(dt, keys);
            if (chosen) fade_out.fade_out();
            if (title.take_settings_request()) settings.open();  // 메뉴에서 "설정"
        }
        settings.update(dt);
        fade_out.update(dt);
        app_.audio.update(dt);  // 소리 칸 시계·음악 페이드 (17c)
        if (chosen && fade_out.phase() == engine::ScreenFade::Phase::Covered) break;
        // 이름 입력 화면에서만 글자 입력을 켜요 (다른 화면에서 한글 입력기가 방향키를 먹지 않게)
        platform.set_text_input(!chosen && title.wants_text());
        if (title.picker()) slot_view.update(dt, *title.picker());
        if (title.wants_text()) name_view.update(dt, title.name_entry());

        // 2) 배경
        if (backdrop) backdrop->update(dt);

        // 3) 그리기: 배경 맵(조명까지) → 덮개 → 로고 → 지금 페이지 → 검은 덮개
        renderer.begin_frame(kClearColor);
        platform.text().begin_frame();
        painter.begin_frame();
        if (backdrop) {
            queue.clear();
            backdrop->render(queue);
            queue.sort();
            renderer.submit(queue, engine::DrawLayer::Ground, engine::DrawLayer::WorldFx);
            renderer.apply_lighting(backdrop->lighting());
            renderer.submit(queue, engine::DrawLayer::Glow, engine::DrawLayer::DebugOverlay);
        }
        const engine::Vec2 screen = renderer.logical_size();
        draw_title_shade(painter, screen);
        if (!settings.is_open()) draw_title_logo(painter, screen, title, 1.0f);  // 설정 화면 뒤로 비치지 않게 (17b)
        switch (title.page()) {
            case game::TitleScreen::Page::Logo:
            case game::TitleScreen::Page::Menu:
                if (!settings.is_open()) draw_title_menu(painter, screen, title);  // 설정 화면이 메뉴 자리를 써요
                break;
            case game::TitleScreen::Page::Slots:
                slot_view.draw(painter, screen, *title.picker(), title.page_seconds());
                break;
            case game::TitleScreen::Page::Name:
                name_view.draw(painter, screen, title.name_entry(), input.composition(), title.page_seconds());
                break;
        }
        settings.draw(painter, screen);  // 설정 화면 (열려 있을 때만, 17b)
        // 검은 덮개: 처음 밝아지기와 고른 뒤 어두워지기 중 더 진한 것
        const float intro = 1.0f - std::clamp(seconds / kFadeInSeconds, 0.0f, 1.0f);
        const float dark = std::max(intro, fade_out.darkness());
        if (dark > 0.0f) {
            renderer.fill_rect({0.0f, 0.0f, screen.x, screen.y},
                               {0, 0, 0, static_cast<std::uint8_t>(std::clamp(dark, 0.0f, 1.0f) * 255.0f)});
        }
        app_.shots.update(dt);
        app_.shots.draw(renderer);
        const bool shot = app_.shots.request(renderer, bindings.pressed(game::Action::Screenshot, input), frames + 1);
        renderer.end_frame();
        app_.shots.presented(shot);
        app_.pacer.wait();  // 프레임 제한 (17b)
        ++frames;
    }
    platform.set_text_input(false);
    if (!chosen || chosen->kind == game::TitleChoice::Kind::Quit) return quit;
    log::info("Title: {} in slot {}", chosen->kind == game::TitleChoice::Kind::NewGame ? "new game" : "continue",
              chosen->slot);
    return *chosen;
}

}  // namespace wind::client
