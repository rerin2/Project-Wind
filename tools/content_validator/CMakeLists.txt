# 콘텐츠 검사 도구 (명세 14.4): 콘텐츠 폴더 전체를 읽고 잘못된 참조까지 찾아요.
# 효과·소리 목록 읽기가 엔진에 있어서 wind_engine_core(SDL 없음)를 빌려 써요. 게임은 이 도구를 몰라요.
add_library(wind_content_audit STATIC
    image_probe.cpp
    content_audit.cpp
    content_audit_maps.cpp
    content_audit_quests.cpp)
target_include_directories(wind_content_audit PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(wind_content_audit PUBLIC wind_engine_core)
wind_set_warnings(wind_content_audit)

add_executable(wind_content_validator main.cpp)
target_link_libraries(wind_content_validator PRIVATE wind_content_audit)
target_compile_definitions(wind_content_validator PRIVATE
    WIND_DEFAULT_CONTENT_DIR="${PROJECT_SOURCE_DIR}/content")
wind_set_warnings(wind_content_validator)

if(WIND_BUILD_TESTS)
    add_executable(wind_content_audit_tests
        tests/image_probe_tests.cpp
        tests/content_audit_tests.cpp)
    target_link_libraries(wind_content_audit_tests PRIVATE wind_content_audit GTest::gtest_main)
    target_compile_definitions(wind_content_audit_tests PRIVATE
        WIND_TEST_CONTENT_DIR="${PROJECT_SOURCE_DIR}/content")
    wind_set_warnings(wind_content_audit_tests)
    gtest_discover_tests(wind_content_audit_tests)
endif()
