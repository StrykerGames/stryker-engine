# A graphics plugin: bright sparks that fly, fall and bounce. Makes its own OpenGL calls for what the core does not offer.
add_library(stryker_engine_sparks STATIC sparks.c)
target_include_directories(stryker_engine_sparks PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(stryker_engine_sparks PUBLIC stryker_engine_graphics stryker_engine_maths PRIVATE opengl32)
