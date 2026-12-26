# How a car moves. Knows nothing about input, drawing or files.
add_library(stryker_engine_vehicle STATIC vehicle.c)
target_include_directories(stryker_engine_vehicle PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(stryker_engine_vehicle PUBLIC stryker_engine_maths)
