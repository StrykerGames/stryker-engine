# A driving camera. Follows anything with a position, heading and speed; does not need the vehicle part.
add_library(stryker_engine_follow_camera STATIC follow_camera.c)
target_include_directories(stryker_engine_follow_camera PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(stryker_engine_follow_camera PUBLIC stryker_engine_camera stryker_engine_maths)
