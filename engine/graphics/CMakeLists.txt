# The graphics core. Needs only OpenGL.
add_library(stryker_engine_graphics STATIC graphics.c)
target_include_directories(stryker_engine_graphics PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(stryker_engine_graphics PUBLIC stryker_engine_error PRIVATE opengl32)
