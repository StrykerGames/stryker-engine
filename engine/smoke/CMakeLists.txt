# A graphics plugin: soft, see-through puffs of smoke. Makes its own OpenGL calls for what the core does not offer.
add_library(stryker_engine_smoke STATIC smoke.c)
target_include_directories(stryker_engine_smoke PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(stryker_engine_smoke PUBLIC stryker_engine_graphics stryker_engine_maths PRIVATE opengl32)
