# Gamepad and keyboard.
add_library(stryker_engine_input STATIC input.c)
target_include_directories(stryker_engine_input PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(stryker_engine_input PUBLIC SDL2::SDL2)
