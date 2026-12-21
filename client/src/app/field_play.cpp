// 이 파일은 무엇을 하나요?
// 한 판의 게임이 실제로 돌아가는 곳이에요 (field_play.hpp 설명 참고).
// 준비물(진행 상태·가방·시계·저장 담당·필드)을 차례로 만들고,
// 판이 끝날 때까지 "입력 확인 -> 계산 -> 그리기"를 계속 반복해요.

#include "app/field_play.hpp"

#include "app/app_context.hpp"
#include "app/boss_hud.hpp"
#include "app/client_options.hpp"
#include "app/cushion_menu_panel.hpp"
#include "app/debug_overlay.hpp"
#include "app/field_audio.hpp"
#include "app/field_session.hpp"
#include "app/field_ui.hpp"
#include "app/frame_shots.hpp"
#include "app/game_start.hpp"
#include "app/hud_info_source.hpp"
#include "app/input_gate.hpp"
#include "app/item_hud.hpp"
#include "app/item_setup.hpp"
#include "app/pause_menu_panel.hpp"
#include "app/quest_alerts.hpp"
#include "app/save_icon_view.hpp"
#include "app/save_keeper.hpp"
#include "app/scripted_input.hpp"
#include "app/settings_keeper.hpp"
#include "app/settings_panel.hpp"
#include "app/transition_view.hpp"
#include "app/ui_sounds.hpp"
#include "app/villager_panel.hpp"
#include "app/world_drawing.hpp"
#include "engine/audio/sdl_audio.hpp"
#include "engine/platform/frame_pacer.hpp"
#include "engine/core/frame_clock.hpp"
#include "engine/fx/screen_fade.hpp"
#include "engine/input/input_state.hpp"
#include "engine/platform/sdl_platform.hpp"
#include "engine/render/render_queue.hpp"
#include "engine/resources/resource_manager.hpp"
#include "engine/ui/ui_painter.hpp"
#include "game/input/input_bindings.hpp"
#include "game/progression/hero_progress.hpp"
#include "game/quests/quest_keeper.hpp"
#include "game/world/boss_record.hpp"
#include "game/world/world_flags.hpp"
#include "game/states/field_state.hpp"
#include "game/ui/save_icon.hpp"
#include "game/world/game_clock.hpp"

#include "wind/log.hpp"
#include "wind/progression/hero_name.hpp"

#include <chrono>
#include <format>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace wind::client {
namespace {

// 스톱워치: 컴퓨터 시계를 바꿔도 거꾸로 가지 않는 시계예요.
using Clock = std::chrono::steady_clock;

// 게임 규칙을 계산하는 박자: 1초에 60번. 화면을 몇 장 그리는지(FPS)와는 따로예요.
constexpr double kFixedStepSeconds = 1.0 / 60.0;
// 컴퓨터가 잠깐 멈췄을 때를 대비한 한계: 한 번에 0.25초, 최대 5박자까지만 몰아서 계산해요.
constexpr double kMaxFrameSeconds = 0.25;
constexpr int kMaxStepsPerFrame = 5;
// 화면을 지울 때 칠하는 바탕색 (아주 어두운 남색)
constexpr engine::Color kClearColor{12, 16, 24, 255};
// 게임 시계: 실제 60초 = 게임 1시간 (명세 6.4), 시작은 아침 9시, F5를 누르면 3시간 건너뛰기
constexpr float kSecondsPerGameHour = 60.0f;
constexpr float kDefaultStartHour = 9.0f;
constexpr float kSkipHours = 3.0f;
// "타이틀로": 화면이 이만큼 어두워진 뒤 타이틀로 가요 (17a)
constexpr float kLeaveSeconds = 0.5f;

}  // namespace

PlayEnd FieldPlay::run(const PlayRequest& request) {
    const ClientOptions& options = app_.options;
    engine::SdlPlatform& platform = app_.platform;
    engine::Renderer& renderer = platform.renderer();
    engine::ResourceManager& resources = app_.resources;
    engine::UiPainter& painter = app_.painter;
    const game::InputBindings& bindings = app_.bindings;
    std::uint64_t& frames = app_.frames;

    // 이 판의 상태: 판마다 새로 만들어서, 타이틀로 갔다 오면 깨끗하게 다시 시작해요.
    // 준비물을 만드는 순서가 중요해요. 나중에 만든 것이 먼저 정리돼요 (필드 → 저장 담당 → 진행 상태).
    FieldUi field_ui;  // HUD 스태미나 바, 지역 이름 배너, UI 시험판(F7)
    // 주인공 진행 상태(능력치·룬): 필드 밖에 하나만 두어 맵을 옮기거나 부활해도 남아요 (13a)
    auto progress = game::HeroProgress::load(options.content_dir, options.start_stats);  // 보통 모두 10 (--stat)
    if (!progress) return PlayEnd::Failed;  // 성장 규칙 파일이 틀리면 최대 HP 같은 값을 정할 수 없어요
    if (options.start_runes > 0) progress->earn(options.start_runes);  // 시험용 --runes (13c)
    // 아이템 도감·가방·맵마다의 바닥 아이템·장비·마술 (14b, 15a, 15b). 도감이 틀리면 시작할 수 없어요
    const auto item_setup = load_item_setup(options, *progress);
    if (!item_setup) return PlayEnd::Failed;
    const game::ItemWorld items{item_setup->bag, item_setup->catalog, item_setup->loot, &item_setup->quick};
    const game::GearWorld gear{item_setup->worn, item_setup->weapons, item_setup->spells};
    // 퀘스트 목록과 공책 (18c). 목록이 틀리면 시작하지 않아요 (도감과 같아요)
    auto quest_catalog = game::QuestKeeper::load_catalog(options.content_dir);
    if (!quest_catalog) return PlayEnd::Failed;
    game::QuestKeeper quests(std::move(*quest_catalog), item_setup->bag, item_setup->catalog, *progress);
    // 게임 시계: 맵을 옮겨도 이어지도록 필드 밖에 둬요 (저장에서 되살릴 수 있게 저장 담당보다 먼저)
    game::GameClock game_clock(options.start_hour.value_or(kDefaultStartHour), kSecondsPerGameHour);
    // 주인공 이름 (17a): 새 게임이면 타이틀에서 지은 이름, 이어하기면 저장에서 되살려요
    std::string hero_name = progression::finish_hero_name(request.hero_name);
    // 월드 깃발 (19b): 쓰러뜨린 보스. 저장에서 되살릴 수 있게 저장 담당보다 먼저
    game::WorldFlags world_flags;
    // 저장 담당 (16b): 이 판의 슬롯, 저장할 상태가 있는 곳. 시작할 곳을 정하며 저장을 불러와요 (손상이면 질문 창)
    SaveKeeper saver(save_folder(options), request.slot,
                     {*progress, item_setup->bag, item_setup->worn, item_setup->quick, item_setup->loot, game_clock,
                      hero_name, quests.log(), world_flags});
    const auto start = choose_start(options, request.new_game, saver, *item_setup, quests.catalog(), platform,
                                    painter, bindings, frames);
    if (!start) return PlayEnd::Quit;  // 미래 버전 저장·창 닫기 등 (이유는 로그에)
    log::info("Playing slot {} as '{}'", request.slot, hero_name);

    // 맵 하나로 필드 화면을 만드는 방법. 처음 시작할 때와 출구로 맵을 옮길 때 같이 써요.
    const game::FieldStress stress{options.fx_stress, options.light_stress};
    auto make_field = [&](std::string_view map_path, std::string_view spawn_id, std::optional<engine::Vec2> feet) {
        auto made = game::FieldState::create(resources, renderer, map_path, kPlayerSheet, renderer.logical_size(),
                                             *progress, items, gear, world_flags, spawn_id, stress,
                                             options.start_weather, feet);
        if (made) made->set_feel(app_.settings.feel());  // 흔들림·번쩍임 세기 (접근성, 새 맵마다, 17b부터 설정)
        return made;
    };
    // 지금 필드와 필드 바꾸기(출구·부활·쉬기)를 맡는 곳 (13b)
    FieldSession session(make_field, *progress, field_ui, saver, resources.content_root());
    if (!session.start(start->map, start->feet)) {
        log::critical("Client cannot start without a valid map; see errors above");
        return PlayEnd::Failed;  // 맵이 잘못되면 시작할 수 없어요 (자세한 이유는 위쪽 로그에 있어요)
    }
    if (start->vitals) session.field().restore_hero(*start->vitals);  // 불러온 HP·MP (스태미나는 가득)
    if (start->fresh) (void)session.save_new_game();  // 새 게임 첫 저장 (17a, 실패하면 배너)
    FieldAudio field_audio(app_.audio);  // 필드 소리·맵 음악 (17d). 첫 장에 맵 음악으로 넘어가요
    // 보스 처치 기록 (19b): 깃발을 세우고 보상 마술을 가르쳐요
    game::BossRecord bosses(world_flags, *progress, item_setup->spells, options.content_dir);

    engine::InputState input;                                // 지금 키보드 상태
    engine::FixedStepClock clock(kFixedStepSeconds, kMaxFrameSeconds, kMaxStepsPerFrame);  // 박자 시계
    engine::RenderQueue queue;                               // 그릴 것 목록
    DebugOverlay overlay;                                    // F3 정보판
    game::SaveIcon save_icon;                                // 저장하면 오른쪽 위 잎 아이콘 (16c)
    const engine::InputState no_input;                       // 옮기는 중에는 키를 안 누른 셈 쳐요
    CushionMenuPanel cushion_menu;                           // 쿠션 메뉴와 레벨업 화면 (13c)
    cushion_menu.set_spells(item_setup->spells, resources.texture(kSpellIconsTexture));  // "마술 칸" 화면 (15f)
    VillagerPanel villager(resources, app_.audio, *item_setup, *progress, quests);  // 대화창(18a)과 상점(18b)
    QuestAlerts quest_alerts(quests, app_.audio);            // 퀘스트 배너와 알림 줄 (18c)
    ItemHud item_hud(*item_setup, *progress, resources.texture(game::kItemIconsTexture),
                     resources.texture(kSpellIconsTexture));  // 무기·마술 칸, 알림 줄 (14b·15b)
    PauseMenuPanel pause_menu(*item_setup, *progress, quests, resources.texture(game::kItemIconsTexture),
                              resources.texture(kSpellIconsTexture));  // 일시정지 메뉴 (15e)
    engine::ScreenFade leaving(kLeaveSeconds);               // "타이틀로" 어두워지기 (17a)
    SettingsPanel settings_panel(app_);                      // 일시정지 메뉴의 "설정" (17b)

    PlayEnd end = PlayEnd::Quit;
    auto last_frame = Clock::now();
    // 여기서부터 판이 끝날 때까지 한 바퀴 = 화면 한 장이에요.
    while (true) {
        // 1~2. 창에서 일어난 일과 키보드 상태를 확인해요.
        input.begin_frame();  // "방금 누름" 기록을 지우고 새 장을 시작
        if (!platform.pump_events(input)) break;  // 창 닫기 버튼을 눌렀어요
        // 시험용 --press·--hold·--type: 정해진 장에서 키를 누르고, 다음 장에서 떼요.
        apply_scripted_presses(options.presses, frames + 1, input);
        apply_scripted_holds(options.holds, frames + 1, input);
        apply_scripted_text(options.typed, frames + 1, input);
        // 설정 화면 (17b): 열려 있으면 키는 설정 화면만 받아요 (아래 메뉴들은 키를 안 누른 셈)
        const bool settings_open = settings_panel.is_open();
        // 메뉴 소리 (17c): 메뉴·설정·시험판이 이미 열려 있던 장에만 (메뉴를 여는 소리는 아래에서)
        const bool ui_was_open = settings_open || cushion_menu.is_open() || pause_menu.is_open() || field_ui.captures_input();
        if (ui_was_open) {
            play_ui_cue(app_.audio, input, bindings, settings_open ? game::UiCueKeys::Settings : game::UiCueKeys::Menu);
        }
        if (settings_open && settings_panel.handle_input(input)) {
            session.field().set_feel(app_.settings.feel());  // 적용: 흔들림·번쩍임을 지금 필드에도
        }
        const engine::InputState& ui_input = settings_open ? no_input : input;
        // UI가 먼저 키를 봐요. 시험판이 열려 있으면 Esc는 시험판만 닫아요.
        bool esc_used = false;
        const UiCommand command = field_ui.handle_input(ui_input, bindings, esc_used);
        // 쿠션 메뉴 (13c): 열려 있으면 키를 메뉴가 써요 (Esc = 떠나기). 이번 장은 게임 입력도 막아요.
        const bool menu_open = cushion_menu.is_open();
        if (menu_open && cushion_menu.handle_input(ui_input, bindings, *progress, session, field_ui)) esc_used = true;
        // 대화창·상점 (18a·18b): 열려 있으면 키를 그 창이 써요 (Esc = 건너뛰기·닫기). 이번 장은 게임 입력도 막아요.
        const bool dialogue_open = villager.is_open();
        if (villager.handle_input(ui_input, bindings, session.field())) esc_used = true;
        // 일시정지 메뉴 (15e): 옮기는 중·쓰러짐·쉬는 중·쿠션 메뉴·시험판·떠나는 중이 아니면 Esc/Tab(I는 가방 탭)으로 열어요.
        const bool intro = session.field().boss_intro_playing();  // 보스 등장 장면 (19c): 메뉴 없이, Enter·Esc는 건너뛰기
        if (intro && (bindings.pressed(game::Action::Confirm, ui_input) || bindings.pressed(game::Action::Back, ui_input))) {
            session.field().skip_boss_intro();
        }
        const bool pause_allowed = !session.busy() && !session.field().hero_down() && !session.field().hero_resting() &&
                                   !menu_open && !dialogue_open && !field_ui.captures_input() && !leaving.busy() && !intro;
        const PauseExit exit = pause_menu.handle_input(ui_input, bindings, session.field(), pause_allowed && !esc_used);
        if (!ui_was_open && pause_menu.is_open()) app_.audio.play(kMenuOpenSound);  // 일시정지 메뉴가 열렸어요
        if (exit == PauseExit::Quit) {
            log::info("Quit requested from the pause menu");
            break;
        }
        if (exit == PauseExit::Settings) settings_panel.open();  // 시스템 탭 "설정" (17b), 메뉴는 아래에 열린 채
        if (exit == PauseExit::ToTitle && !leaving.busy()) {
            log::info("Back to the title requested from the pause menu (progress since the last save is not saved)");
            leaving.fade_out();  // 다 어두워지면 끝나요
        }
        if (options.max_frames && frames >= *options.max_frames) {
            log::info("Reached --max-frames {}", *options.max_frames);
            break;  // 시험용: 정해진 장수를 다 그렸어요
        }
        if (bindings.pressed(game::Action::ToggleDebug, ui_input)) overlay.toggle();  // F3
        if (bindings.pressed(game::Action::SkipTime, ui_input) || command == UiCommand::SkipTime) {
            game_clock.skip_hours(kSkipHours);  // F5 (또는 시험판 버튼): 시간 3시간 앞으로
            log::info("Time skipped to {}", game_clock.text());
        }
        if (bindings.pressed(game::Action::NextWeather, ui_input) || command == UiCommand::NextWeather) {
            session.field().next_weather();  // F6 (또는 시험판 버튼): 다음 날씨
        }

        // 지난 장을 그린 뒤로 시간이 얼마나 흘렀는지 재요.
        const auto now = Clock::now();
        const double frame_seconds = std::chrono::duration<double>(now - last_frame).count();
        last_frame = now;
        saver.add_play_time(frame_seconds);  // 플레이 시간 (저장 파일, 16b)
        save_icon.update(static_cast<float>(frame_seconds), saver.saves_done());  // 저장 횟수가 늘면 아이콘 (16c)
        leaving.update(static_cast<float>(frame_seconds));
        app_.audio.update(static_cast<float>(frame_seconds));  // 소리 칸 시계·음악 페이드 (17c)
        if (leaving.phase() == engine::ScreenFade::Phase::Covered) {
            end = PlayEnd::ToTitle;  // 다 어두워졌어요: 타이틀로
            break;
        }

        // 시험용 --auto-move: 정해진 방향키를 계속 누르고 있는 것처럼 해요.
        if (options.auto_move) input.set_key(move_key(*options.auto_move), true);
        // 맵을 옮기는 중(페이드)·UI 창·떠나는 중이면 캐릭터가 움직이지 않게 키를 막아요.
        const InputGate gate{session.busy() || leaving.busy(), field_ui.captures_input(), menu_open,
                             pause_menu.captures_input(), dialogue_open, intro};
        const engine::InputState& game_input = gate.blocks_game() ? no_input : input;

        // 3. 누른 키를 필드에 알려 줘요 (구르기 버튼은 메모장에 적어 둬요).
        session.field().handle_input(game_input, bindings);
        // 4. 박자 시계가 "몇 번 계산해"라고 알려 준 만큼 게임 규칙을 계산해요.
        //    쿠션 메뉴나 대화창·상점(18a·18b)이 열려 있으면 게임 시간이 멈춰요: 시계는 흘려보내고 박자는 돌리지 않아요 (명세 8.7)
        const int ticks = clock.advance(frame_seconds);
        const int steps = cushion_menu.is_open() || villager.is_open() ? 0 : ticks;
        std::vector<game::BossDefeat> boss_defeats;  // 이번 장에 쓰러뜨린 보스 (19b)
        for (int i = 0; i < steps; ++i) {
            if (session.field().boss_intro_playing()) break;  // 등장 장면 동안 게임 시간이 멈춰요 (19c, 메뉴와 같아요)
            session.field().fixed_update(clock.step_seconds(), game_input, bindings);
            quests.step(session.field().combat(), session.map());  // 쓰러뜨린 몬스터·맵·가방 → 퀘스트 공책 (18c)
            for (auto& defeat : bosses.step(session.field().combat(), session.field().map_id())) {
                boss_defeats.push_back(std::move(defeat));  // 깃발·마술은 이미 됐어요. 배너와 저장은 아래에서 한 번
            }
            game_clock.advance(clock.step_seconds());
        }
        for (const auto& defeat : boss_defeats) {
            // 배너 하나에 처치와 새 마술을 함께 (배너는 마지막 글만 보여 줘요)
            std::string text = defeat.boss_name + " 처치";
            if (!defeat.spell_name.empty()) text += " — 새 마술: " + defeat.spell_name;
            field_ui.announce(text);
        }
        if (!boss_defeats.empty()) (void)session.save_after_boss();  // 깃발·룬·마술을 잃지 않게 자동 저장 (19b)
        session.field().set_quest_marks(quests.marks_for(session.field().npcs()));  // 머리 위 "!"·"?" (18d)
        // 5. 그림 넘기기, 먼지·잔상, 카메라는 화면 한 장마다 해요. alpha: 두 박자 사이 어디쯤인지
        session.field().frame_update(frame_seconds, clock.alpha(), game_clock.hour());
        // 출구·쉬기·부활(Enter 또는 2.5초) 요청을 보고 맵 옮기기를 진행해요. 다 가려지면 새 필드로 바뀌어요.
        session.update(static_cast<float>(frame_seconds), field_ui.fallen_ready(),
                       bindings.pressed(game::Action::Confirm, game_input));
        field_audio.update(session.field());  // 모인 소리 내기, 맵이 바뀌었으면 음악 교차 페이드 (17d)
        if (!session.busy() && session.take_menu_request()) cushion_menu.open();  // 쉬기가 끝나면 쿠션 메뉴 (13c)
        cushion_menu.update(static_cast<float>(frame_seconds));
        villager.update(static_cast<float>(frame_seconds), session.field());  // 말을 걸었으면 열기, 글자 진행 (18a·18b)
        if (session.field().take_rune_recovered()) field_ui.announce("룬을 되찾았다");  // 흔적을 되찾았으면 배너 (14e)
        quest_alerts.update(!villager.visible() && !session.busy(), field_ui, item_hud);  // 대화가 끝난 뒤에 (18c)
        field_ui.update(static_cast<float>(frame_seconds), collect_hud_info(session.field(), *progress));
        item_hud.update(static_cast<float>(frame_seconds), session.field());  // 알림·무기·마술 칸 (14b·15b)
        // 일시정지 메뉴: 쓰러짐·쉬기·맵 옮기기·쿠션 메뉴가 되면 저절로 닫혀요 (15e)
        pause_menu.update(static_cast<float>(frame_seconds), pause_allowed && !cushion_menu.is_open());
        // 설정 화면은 일시정지 메뉴 위에서만: 메뉴가 저절로 닫히면(쓰러짐 등) 적용 안 한 변경은 버리고 같이 닫아요
        if (settings_panel.is_open() && !pause_menu.is_open()) settings_panel.close();
        settings_panel.update(static_cast<float>(frame_seconds));

        // 6. 그리기: 화면을 바탕색으로 지우고 월드부터 그려요 (조명·피해 숫자·흑백까지)
        renderer.begin_frame(kClearColor);
        platform.text().begin_frame();
        painter.begin_frame();
        draw_world(renderer, painter, queue, session.field());
        // 7. HUD와 메뉴. 화면 가리기보다 아래라서 맵과 함께 어두워져요.
        const engine::Vec2 screen = renderer.logical_size();
        if (!villager.visible() && !session.field().boss_intro_playing()) {  // 대화·상점(18a·18b)·등장 장면(19c)에는 치워요
            field_ui.draw_hud(painter, screen);
            item_hud.draw(painter, screen);  // 왼쪽 아래 무기·마술 칸과 알림 줄 (14b·15b)
        }
        draw_boss_hud(painter, screen, session.field().boss_hud());  // 검은 띠·이름 자막·보스 바·번쩍임 (19c)
        villager.draw(painter, screen);    // 대화창·상점 (18a·18b)
        pause_menu.draw(painter, screen);  // 일시정지 메뉴 (15e)
        settings_panel.draw(painter, screen);  // 설정 화면 (17b, 메뉴 위)
        // 8. 맵을 옮기는 중이면 화면을 검게 가려요. 아이리스는 주인공을 가운데 두고 오므라들어요.
        draw_transition(renderer, session.fade(), session.field().focus_on_screen());
        draw_notice(painter, session.notice());
        cushion_menu.draw(painter, screen, *progress);  // 쿠션 메뉴·레벨업 화면 (13c)
        draw_save_icon(renderer, screen, save_icon);    // 화면 가리기 위에 보여요 (쉬기 저장은 페이드 중, 16c)
        field_ui.draw_panels(painter, screen);          // UI 시험판 (F7)
        draw_transition(renderer, leaving, screen * 0.5f);  // "타이틀로" 어두워지기 (17a, 맨 위)
        // 9. 디버그 정보판은 맨 나중에 그려요 (그래야 가려지지 않아요).
        overlay.record_frame(frame_seconds);
        const std::string ui_line =
            std::format("ui text draws {}  cached {}  clipped {}", platform.text().draws_this_frame(),
                        platform.text().cached(), painter.clipped_this_frame());
        overlay.draw(renderer, session.field().debug_info(), resources.stats(), clock.dropped_frames(),
                     game_clock.text(), ui_line);
        // 지난번 "찰칵" 효과가 아직 남아 있으면 맨 위에 그려요. F12 / --screenshot-at이면 이번 화면을 찍어요.
        app_.shots.update(static_cast<float>(frame_seconds));
        app_.shots.draw(renderer);
        const bool shot = app_.shots.request(renderer, bindings.pressed(game::Action::Screenshot, input), frames + 1);
        renderer.end_frame();  // 다 그린 그림을 화면에 "짠" 하고 보여 줘요
        app_.shots.presented(shot);
        app_.pacer.wait();  // 프레임 제한 (17b): 남은 시간만큼 쉬어요
        ++frames;
    }

    session.shutdown();  // 필드 화면부터 정리 (그림 관리자보다 먼저)
    return end;
}

}  // namespace wind::client
