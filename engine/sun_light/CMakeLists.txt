# A graphics plugin: textured meshes lit by one distant light.
add_library(stryker_engine_sun_light STATIC sun_light.c)
target_include_directories(stryker_engine_sun_light PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(stryker_engine_sun_light PUBLIC stryker_engine_graphics stryker_engine_maths)
