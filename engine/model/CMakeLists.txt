# Loads OBJ files into plain arrays.
add_library(stryker_engine_model STATIC model.c)
target_include_directories(stryker_engine_model PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(stryker_engine_model PUBLIC stryker_engine_error stryker_engine_maths)
