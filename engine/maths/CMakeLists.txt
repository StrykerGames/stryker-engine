# Vectors, matrices and unit conversions. Shared by the other parts.
add_library(stryker_engine_maths STATIC math3d.c units.c)
target_include_directories(stryker_engine_maths PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
