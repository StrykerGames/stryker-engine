# Loads BMP files into plain pixels. SDL2 is used inside only, not in the header.
add_library(stryker_engine_image STATIC image.c)
target_include_directories(stryker_engine_image PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(stryker_engine_image PUBLIC stryker_engine_error PRIVATE SDL2::SDL2)
