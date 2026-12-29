add_executable(aegis_tests
    test_theme.cpp
    test_layout.cpp
    test_config.cpp
    test_widgets_basic.cpp
    test_widgets_input.cpp
    test_widgets_popup.cpp
    test_menu.cpp
    test_demo_logic.cpp
)
target_link_libraries(aegis_tests PRIVATE aegis_imgui Catch2::Catch2WithMain)
target_include_directories(aegis_tests PRIVATE ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/demo)
if(MSVC)
    target_compile_options(aegis_tests PRIVATE /utf-8 /W4)
endif()

include(Catch)
catch_discover_tests(aegis_tests)
