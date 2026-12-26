# A graphics plugin: textured meshes, ground grid and box outlines.
add_library(stryker_engine_basic_drawing STATIC basic_drawing.c)
target_include_directories(stryker_engine_basic_drawing PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(stryker_engine_basic_drawing PUBLIC stryker_engine_graphics stryker_engine_maths)
