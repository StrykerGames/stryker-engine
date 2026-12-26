# Tyre squeal and crash thud as plain samples. Does not play them, so any audio library can be used.
add_library(stryker_engine_car_sounds STATIC car_sounds.c)
target_include_directories(stryker_engine_car_sounds PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
