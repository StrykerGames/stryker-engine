# The test program: connects the parts, and owns the window, loop and timing.
add_executable(stryker_engine
    main.c
    car_audio.c
    fly_camera.c
    timer.c
)
target_link_libraries(stryker_engine PRIVATE
    stryker_engine_error
    stryker_engine_maths
    stryker_engine_graphics
    stryker_engine_basic_drawing
    stryker_engine_sun_light
    stryker_engine_smoke
    stryker_engine_sparks
    stryker_engine_camera
    stryker_engine_follow_camera
    stryker_engine_collision
    stryker_engine_vehicle
    stryker_engine_engine_sound
    stryker_engine_car_sounds
    stryker_engine_input
    stryker_engine_model
    stryker_engine_image
    SDL2::SDL2
    opengl32
)

if(STRYKER_ENGINE_RELEASE)
    # Models are in the assets folder beside the program, wherever that is.
    target_compile_definitions(stryker_engine PRIVATE ASSET_FOLDER="assets" ASSETS_BESIDE_PROGRAM)
else()
    # Models are read straight from the project folder, so changes show without rebuilding.
    target_compile_definitions(stryker_engine PRIVATE ASSET_FOLDER="${CMAKE_SOURCE_DIR}/assets")
endif()
