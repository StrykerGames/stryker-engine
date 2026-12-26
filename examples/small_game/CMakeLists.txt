# A small complete game. It lists only the parts it uses; each brings along whatever it needs itself.
add_executable(small_game main.c)
target_link_libraries(small_game PRIVATE
    stryker_engine_basic_drawing
    stryker_engine_sun_light
    stryker_engine_follow_camera
    stryker_engine_vehicle
    stryker_engine_input
    stryker_engine_model
    SDL2::SDL2
)
target_compile_definitions(small_game PRIVATE MODEL_PATH="${CMAKE_CURRENT_SOURCE_DIR}/../../assets/test_car.obj")
