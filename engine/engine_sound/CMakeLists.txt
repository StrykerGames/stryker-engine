# Makes the sound of a car engine as plain samples. Does not play it, so any audio library can be used.
add_library(stryker_engine_engine_sound STATIC engine_sound.c)
target_include_directories(stryker_engine_engine_sound PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(stryker_engine_engine_sound PUBLIC stryker_engine_maths)
