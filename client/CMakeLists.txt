# 이 파일은 무엇을 하나요?
# 게임 클라이언트를 "어떤 재료(소스 파일)로, 어떤 묶음으로" 만들지 적은 조립 설명서예요.
# 레고처럼 작은 묶음(라이브러리)을 먼저 만들고, 그것들을 합쳐 실행 파일(.exe)을 만들어요.
#
# SDL3(창·키보드·그리기 도구 상자)는 engine/platform, engine/render(renderer.cpp),
# engine/resources 안에서만 써요. 나머지 엔진·게임 코드는 SDL 없이도 테스트할 수 있어요.
# (창을 띄우지 않고 숙제 검사를 할 수 있다는 뜻이에요.)

# 묶음 1: 실행 설정 읽기, 스크린샷 파일 이름 만들기 (SDL 없음). 기본 자료 폴더는 저장소의 content/ 폴더예요.
add_library(wind_client_options STATIC
    src/app/client_options.cpp
    src/app/option_values.cpp
    src/app/screenshot_name.cpp)
target_include_directories(wind_client_options PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(wind_client_options PUBLIC wind::shared wind_engine_core)  # 키 이름표 (17b)
# 코드 안의 WIND_DEFAULT_CONTENT_DIR 자리에 content 폴더의 실제 위치를 채워 넣어요.
target_compile_definitions(wind_client_options PUBLIC
    WIND_DEFAULT_CONTENT_DIR="${PROJECT_SOURCE_DIR}/content")
wind_set_warnings(wind_client_options)

# 묶음 2: 엔진 핵심 (SDL 없음): 박자 시계, 좌표 계산, 카메라(+앞보기), 키보드 출석부, 소리 규칙(17c),
# 애니메이션, 그리기 순서표, 타일맵 배치, 파티클(먼지 같은 작은 점)
add_library(wind_engine_core STATIC
    src/engine/core/frame_clock.cpp
    src/engine/map/coordinates.cpp
    src/engine/map/tilemap_renderer.cpp
    src/engine/map/tile_animation.cpp
    src/engine/camera/camera2d.cpp
    src/engine/camera/look_ahead.cpp
    src/engine/input/input_state.cpp
    src/engine/input/key_names.cpp
    src/engine/animation/sprite_sheet.cpp
    src/engine/animation/animator.cpp
    src/engine/animation/sprite_sheet_loader.cpp
    src/engine/render/render_queue.cpp
    src/engine/render/desaturate.cpp
    src/engine/fx/particle_pool.cpp
    src/engine/fx/particle_random.cpp
    src/engine/fx/particle_spawn.cpp
    src/engine/fx/particle_emitter.cpp
    src/engine/fx/particle_effect_loader.cpp
    src/engine/fx/particle_drawing.cpp
    src/engine/fx/screen_fade.cpp
    src/engine/fx/iris_mask.cpp
    src/engine/light/light_animation.cpp
    src/engine/light/light_drawing.cpp
    src/engine/tween/easing.cpp
    src/engine/tween/tween.cpp
    src/engine/text/utf8.cpp
    src/engine/text/text_layout.cpp
    src/engine/ui/nine_slice.cpp
    src/engine/ui/focus_list.cpp
    src/engine/ui/ui_theme_loader.cpp
    src/engine/audio/sound_catalog.cpp
    src/engine/audio/sound_catalog_loader.cpp
    src/engine/audio/voice_pool.cpp
    src/engine/audio/music_fader.cpp)
target_include_directories(wind_engine_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(wind_engine_core PUBLIC wind::shared)
wind_set_warnings(wind_engine_core)

# 묶음 3: 게임 핵심 (SDL 없음)
#   input/        : 키 버튼표, 가고 싶은 방향, 버튼 메모장(입력 버퍼)
#   physics/      : 발 상자와 벽 충돌 (미끄러지기, 모서리 보정)
#   entities/     : 캐릭터 다리(Mover), 바라보는 방향, 스태미나, 상태 전이 표
#   combat/       : 칼 휘두르기 진행(AttackRunner), 히트박스 배치, 허수아비, 맞았는지 판정
#   monsters/     : 몬스터 한 마리의 행동 (대기·배회·알아채기·쫓기·예고·덮치기·복귀), 한 박자 걷기
#   presentation/ : 먼지, 잔상 같은 보여 주기용 효과 (그리기 목록에 넣기까지만, SDL은 안 씀)
#   world/        : 게임 시계, 맵 옮기기 순서
#   progression/  : 주인공 진행 상태(능력치·룬, 필드 밖에 하나), 파생값 → 몸 숫자 (13a)
#   save/         : 게임 상태 ⇄ 저장 모양, 콘텐츠 확인, 시작할 때 저장 고르기 (16b)
#   states/field_assets : 필드 화면 준비물(맵·캐릭터·효과 파일) 읽기
add_library(wind_game_core STATIC
    src/game/input/input_bindings.cpp
    src/game/input/key_binding_set.cpp
    src/game/input/movement_intent.cpp
    src/game/input/input_buffer.cpp
    src/game/physics/tile_collision.cpp
    src/game/physics/body_separation.cpp
    src/game/entities/facing.cpp
    src/game/entities/mover.cpp
    src/game/entities/stamina.cpp
    src/game/entities/mana.cpp
    src/game/entities/health.cpp
    src/game/entities/hit_reaction.cpp
    src/game/entities/character_state.cpp
    src/game/entities/hero_rest.cpp
    src/game/entities/potion_drinker.cpp
    src/game/entities/player_motion.cpp
    src/game/combat/hitbox_placement.cpp
    src/game/combat/attack_runner.cpp
    src/game/combat/training_dummy.cpp
    src/game/combat/projectile.cpp
    src/game/combat/spell_caster.cpp
    src/game/combat/combat_random.cpp
    src/game/combat/knock_sway.cpp
    src/game/combat/hit_stop.cpp
    src/game/combat/slow_motion.cpp
    src/game/combat/sim_time_scale.cpp
    src/game/combat/hit_resolution.cpp
    src/game/combat/hero_strike.cpp
    src/game/combat/enemy_shots.cpp
    src/game/monsters/monster.cpp
    src/game/monsters/monster_moves.cpp
    src/game/monsters/monster_senses.cpp
    src/game/monsters/monster_tactics.cpp
    src/game/presentation/dust_emitter.cpp
    src/game/presentation/field_sounds.cpp
    src/game/presentation/footstep_lookup.cpp
    src/game/presentation/stride_counter.cpp
    src/game/presentation/afterimage_trail.cpp
    src/game/presentation/player_sprite.cpp
    src/game/presentation/combat_view.cpp
    src/game/presentation/enemy_bar_drawing.cpp
    src/game/presentation/monster_pose.cpp
    src/game/presentation/monster_marks.cpp
    src/game/presentation/hurt_vignette.cpp
    src/game/presentation/hero_blink.cpp
    src/game/presentation/death_fx.cpp
    src/game/presentation/monster_view.cpp
    src/game/presentation/slash_arc.cpp
    src/game/presentation/ambient_particles.cpp
    src/game/presentation/field_lighting.cpp
    src/game/presentation/title_backdrop.cpp
    src/game/presentation/field_effects.cpp
    src/game/presentation/field_camera.cpp
    src/game/presentation/spell_view.cpp
    src/game/presentation/beam_view.cpp
    src/game/presentation/shadow_drawing.cpp
    src/game/presentation/screen_shake.cpp
    src/game/presentation/damage_numbers.cpp
    src/game/presentation/field_combat_fx.cpp
    src/game/presentation/cushion_view.cpp
    src/game/presentation/npc_view.cpp
    src/game/presentation/boss_gate_view.cpp
    src/game/presentation/debug_boxes.cpp
    src/game/presentation/rune_orbs.cpp
    src/game/presentation/loot_view.cpp
    src/game/presentation/drink_view.cpp
    src/game/presentation/rune_trace_view.cpp
    src/game/presentation/weather_system.cpp
    src/game/presentation/fog_layer.cpp
    src/game/presentation/field_atmosphere.cpp
    src/game/world/game_clock.cpp
    src/game/world/map_travel.cpp
    src/game/world/respawn_trigger.cpp
    src/game/world/travel_targets.cpp
    src/game/world/start_place.cpp
    src/game/world/rest_rules.cpp
    src/game/world/exit_watcher.cpp
    src/game/world/npc.cpp
    src/game/world/boss_gate.cpp
    src/game/world/world_flags.cpp
    src/game/world/boss_record.cpp
    src/game/shop/shop_counter.cpp
    src/game/quests/quest_keeper.cpp
    src/game/ui/area_banner.cpp
    src/game/ui/delayed_bar.cpp
    src/game/ui/hud_bar_layout.cpp
    src/game/ui/fallen_screen.cpp
    src/game/ui/level_up_sheet.cpp
    src/game/ui/cushion_menu.cpp
    src/game/ui/dialogue_box.cpp
    src/game/ui/shop_screen.cpp
    src/game/ui/loot_toasts.cpp
    src/game/ui/bag_screen.cpp
    src/game/ui/pause_menu.cpp
    src/game/ui/quest_list.cpp
    src/game/ui/spell_slot_sheet.cpp
    src/game/ui/rune_counter.cpp
    src/game/ui/startup_question.cpp
    src/game/ui/title_menu.cpp
    src/game/ui/key_binding_sheet.cpp
    src/game/ui/settings_menu.cpp
    src/game/ui/ui_sound_cue.cpp
    src/game/ui/slot_picker.cpp
    src/game/ui/name_entry.cpp
    src/game/ui/title_screen.cpp
    src/game/ui/save_icon.cpp
    src/game/states/field_assets.cpp
    src/game/states/field_combat.cpp
    src/game/states/field_rest.cpp
    src/game/states/field_talk.cpp
    src/game/states/field_items.cpp
    src/game/states/field_arms.cpp
    src/game/states/field_spells.cpp
    src/game/states/field_runes.cpp
    src/game/items/drop_roll.cpp
    src/game/items/map_loot.cpp
    src/game/items/loot_store.cpp
    src/game/items/weapon_rack.cpp
    src/game/combat/spell_shelf.cpp
    src/game/combat/hero_magic.cpp
    src/game/combat/hero_beam.cpp
    src/game/items/field_loot.cpp
    src/game/progression/hero_progress.cpp
    src/game/progression/hero_tuning.cpp
    src/game/save/save_capture.cpp
    src/game/save/save_apply.cpp
    src/game/save/save_content_check.cpp
    src/game/save/save_picker.cpp
    src/game/save/save_repair.cpp
    src/game/save/slot_summary.cpp
    src/game/settings/settings_file.cpp
    src/game/save/wake_place.cpp)
target_link_libraries(wind_game_core PUBLIC wind_engine_core)
wind_set_warnings(wind_game_core)

# 최종 결과물: 클라이언트 실행 파일. SDL3를 파일 안에 함께 넣어서(정적 링크) DLL 없이 실행돼요.
add_executable(wind_client
    src/main.cpp
    src/app/client_app.cpp
    src/app/debug_overlay.cpp
    src/app/screenshot_flash.cpp
    src/app/scripted_input.cpp
    src/app/field_ui.cpp
    src/app/field_session.cpp
    src/app/rest_hud.cpp
    src/app/cushion_menu_view.cpp
    src/app/cushion_menu_panel.cpp
    src/app/dialogue_panel.cpp
    src/app/dialogue_view.cpp
    src/app/item_text.cpp
    src/app/shop_panel.cpp
    src/app/shop_view.cpp
    src/app/villager_panel.cpp
    src/app/quest_alerts.cpp
    src/app/damage_number_drawing.cpp
    src/app/loot_toast_drawing.cpp
    src/app/bag_screen_view.cpp
    src/app/item_hud.cpp
    src/app/pause_menu_panel.cpp
    src/app/pause_menu_view.cpp
    src/app/menu_gear_page.cpp
    src/app/menu_spell_page.cpp
    src/app/menu_stats_page.cpp
    src/app/menu_quest_page.cpp
    src/app/ui_text.cpp
    src/app/hud_info_source.cpp
    src/app/quick_slots_hud.cpp
    src/app/spell_slot_view.cpp
    src/app/hands_hud.cpp
    src/app/item_setup.cpp
    src/app/save_keeper.cpp
    src/app/save_icon_view.cpp
    src/app/game_start.cpp
    src/app/startup_prompt.cpp
    src/app/ui_test_panel.cpp
    src/app/ui_resources.cpp
    src/app/transition_view.cpp
    src/app/frame_shots.cpp
    src/app/field_play.cpp
    src/app/world_drawing.cpp
    src/app/title_scene.cpp
    src/app/settings_keeper.cpp
    src/app/settings_panel.cpp
    src/app/settings_view.cpp
    src/app/title_view.cpp
    src/app/slot_list_view.cpp
    src/app/name_entry_view.cpp
    src/engine/ui/ui_painter.cpp
    src/engine/platform/sdl_platform.cpp
    src/engine/platform/frame_pacer.cpp
    src/engine/audio/sound_buffer.cpp
    src/engine/audio/sdl_audio.cpp
    src/app/ui_sounds.cpp
    src/app/field_audio.cpp
    src/engine/render/renderer.cpp
    src/engine/render/frame_readback.cpp
    src/engine/render/surface_painter.cpp
    src/engine/render/text_renderer.cpp
    src/engine/resources/resource_manager.cpp
    src/game/states/field_state.cpp
    src/game/states/field_sprites.cpp
    src/game/states/field_textures.cpp)
target_link_libraries(wind_client PRIVATE wind_client_options wind_game_core SDL3_ttf::SDL3_ttf SDL3::SDL3)
wind_set_warnings(wind_client)

if(WIND_BUILD_TESTS)
    # 숙제 검사(테스트) 프로그램. 창을 열지 않아요.
    # 창이 잘 뜨는지는 --max-frames로 실제 실행해서 따로 확인해요.
    add_executable(wind_client_tests
        tests/client_options_tests.cpp
        tests/frame_clock_tests.cpp
        tests/coordinates_tests.cpp
        tests/camera_tests.cpp
        tests/input_state_tests.cpp
        tests/input_bindings_tests.cpp
        tests/movement_intent_tests.cpp
        tests/input_buffer_tests.cpp
        tests/animator_tests.cpp
        tests/sprite_sheet_loader_tests.cpp
        tests/render_queue_tests.cpp
        tests/tilemap_renderer_tests.cpp
        tests/tile_animation_tests.cpp
        tests/tile_collision_tests.cpp
        tests/body_separation_tests.cpp
        tests/facing_tests.cpp
        tests/mover_tests.cpp
        tests/stamina_tests.cpp
        tests/mana_tests.cpp
        tests/health_tests.cpp
        tests/hit_reaction_tests.cpp
        tests/player_motion_tests.cpp
        tests/character_state_tests.cpp
        tests/hitbox_placement_tests.cpp
        tests/attack_runner_tests.cpp
        tests/training_dummy_tests.cpp
        tests/projectile_tests.cpp
        tests/spell_view_tests.cpp
        tests/beam_view_tests.cpp
        tests/screen_shake_tests.cpp
        tests/damage_numbers_tests.cpp
        tests/spell_caster_tests.cpp
        tests/combat_random_tests.cpp
        tests/knock_sway_tests.cpp
        tests/hit_stop_tests.cpp
        tests/slow_motion_tests.cpp
        tests/sim_time_scale_tests.cpp
        tests/hit_resolution_tests.cpp
        tests/field_combat_tests.cpp
        tests/hero_progress_tests.cpp
        tests/hero_tuning_tests.cpp
        tests/hero_rest_tests.cpp
        tests/rest_rules_tests.cpp
        tests/exit_watcher_tests.cpp
        tests/travel_targets_tests.cpp
        tests/field_rest_tests.cpp
        tests/field_talk_tests.cpp
        tests/cushion_view_tests.cpp
        tests/npc_view_tests.cpp
        tests/level_up_sheet_tests.cpp
        tests/cushion_menu_tests.cpp
        tests/dialogue_box_tests.cpp
        tests/shop_screen_tests.cpp
        tests/shop_counter_tests.cpp
        tests/quest_story_tests.cpp
        tests/quest_list_tests.cpp
        tests/rune_counter_tests.cpp
        tests/rune_orbs_tests.cpp
        tests/drop_roll_tests.cpp
        tests/map_loot_tests.cpp
        tests/loot_store_tests.cpp
        tests/field_loot_tests.cpp
        tests/loot_view_tests.cpp
        tests/loot_toasts_tests.cpp
        tests/bag_screen_tests.cpp
        tests/pause_menu_tests.cpp
        tests/input_gate_tests.cpp
        tests/spell_slot_sheet_tests.cpp
        tests/potion_drinker_tests.cpp
        tests/field_items_tests.cpp
        tests/field_arms_tests.cpp
        tests/field_spells_tests.cpp
        tests/hero_magic_tests.cpp
        tests/hero_beam_tests.cpp
        tests/field_runes_tests.cpp
        tests/rune_trace_view_tests.cpp
        tests/enemy_shots_tests.cpp
        tests/monster_senses_tests.cpp
        tests/monster_tests.cpp
        tests/monster_tactics_tests.cpp
        tests/boss_gate_tests.cpp
        tests/boss_record_tests.cpp
        tests/world_flags_tests.cpp
        tests/monster_pose_tests.cpp
        tests/monster_view_tests.cpp
        tests/hurt_vignette_tests.cpp
        tests/hero_blink_tests.cpp
        tests/death_fx_tests.cpp
        tests/desaturate_tests.cpp
        tests/field_combat_fx_tests.cpp
        tests/slash_arc_tests.cpp
        tests/combat_view_tests.cpp
        tests/particle_pool_tests.cpp
        tests/look_ahead_tests.cpp
        tests/dust_emitter_tests.cpp
        tests/field_sounds_tests.cpp
        tests/footstep_lookup_tests.cpp
        tests/stride_counter_tests.cpp
        tests/easing_tests.cpp
        tests/tween_tests.cpp
        tests/utf8_tests.cpp
        tests/text_layout_tests.cpp
        tests/nine_slice_tests.cpp
        tests/focus_list_tests.cpp
        tests/ui_theme_loader_tests.cpp
        tests/area_banner_tests.cpp
        tests/delayed_bar_tests.cpp
        tests/hud_bar_layout_tests.cpp
        tests/fallen_screen_tests.cpp
        tests/screenshot_name_tests.cpp
        tests/save_apply_tests.cpp
        tests/save_content_check_tests.cpp
        tests/save_picker_tests.cpp
        tests/save_repair_tests.cpp
        tests/slot_summary_tests.cpp
        tests/title_menu_tests.cpp
        tests/key_names_tests.cpp
        tests/key_binding_set_tests.cpp
        tests/key_binding_sheet_tests.cpp
        tests/settings_file_tests.cpp
        tests/settings_menu_tests.cpp
        tests/sound_catalog_loader_tests.cpp
        tests/voice_pool_tests.cpp
        tests/music_fader_tests.cpp
        tests/audio_volumes_tests.cpp
        tests/ui_sound_cue_tests.cpp
        tests/slot_picker_tests.cpp
        tests/name_entry_tests.cpp
        tests/title_screen_tests.cpp
        tests/save_icon_tests.cpp
        tests/wake_place_tests.cpp
        tests/startup_question_tests.cpp
        tests/particle_effect_loader_tests.cpp
        tests/particle_spawn_tests.cpp
        tests/particle_emitter_tests.cpp
        tests/particle_drawing_tests.cpp
        tests/ambient_particles_tests.cpp
        tests/light_animation_tests.cpp
        tests/light_drawing_tests.cpp
        tests/field_lighting_tests.cpp
        tests/screen_fade_tests.cpp
        tests/iris_mask_tests.cpp
        tests/game_clock_tests.cpp
        tests/map_travel_tests.cpp
        tests/respawn_trigger_tests.cpp
        tests/field_assets_tests.cpp
        tests/weather_system_tests.cpp
        tests/field_atmosphere_tests.cpp)
    target_link_libraries(wind_client_tests PRIVATE wind_client_options wind_game_core GTest::gtest_main)
    # 테스트가 저장소의 진짜 자료(content 폴더)를 찾을 수 있게 위치를 알려 줘요.
    target_compile_definitions(wind_client_tests PRIVATE
        WIND_TEST_CONTENT_DIR="${PROJECT_SOURCE_DIR}/content")
    wind_set_warnings(wind_client_tests)
    gtest_discover_tests(wind_client_tests)  # TEST 하나하나를 ctest 목록에 올려요
endif()
