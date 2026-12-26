cmake_minimum_required(VERSION 3.20)
project(stryker_engine VERSION 0.1.0 LANGUAGES C)

# Turn on to make a folder that works on other PCs: see "Make a release" in README.md.
option(STRYKER_ENGINE_RELEASE "Build programs that can be moved to another PC" OFF)

# Include debug information unless another build type is requested.
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

# C17, without compiler-specific extensions (-std=c17, not -std=gnu17).
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra)

# Put the programs straight in the build folder.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# SDL2 is kept inside the project. SDL2_NO_MWINDOWS keeps the console for printf, except in a release.
if(NOT STRYKER_ENGINE_RELEASE)
    set(SDL2_NO_MWINDOWS ON)
endif()
find_package(SDL2 REQUIRED CONFIG
    PATHS ${CMAKE_SOURCE_DIR}/third_party/SDL2 NO_DEFAULT_PATH)

# The programs need SDL2.dll beside them to start.
get_target_property(SDL2_DLL SDL2::SDL2 IMPORTED_LOCATION)
file(COPY ${SDL2_DLL} DESTINATION ${CMAKE_BINARY_DIR})

# Each engine part is its own library. It can only include headers from the parts it links,
# so its target_link_libraries line is the full list of what it depends on.
add_subdirectory(engine/error)
add_subdirectory(engine/maths)
add_subdirectory(engine/graphics)
add_subdirectory(engine/basic_drawing)
add_subdirectory(engine/sun_light)
add_subdirectory(engine/smoke)
add_subdirectory(engine/sparks)
add_subdirectory(engine/camera)
add_subdirectory(engine/follow_camera)
add_subdirectory(engine/collision)
add_subdirectory(engine/vehicle)
add_subdirectory(engine/engine_sound)
add_subdirectory(engine/car_sounds)
add_subdirectory(engine/input)
add_subdirectory(engine/model)
add_subdirectory(engine/image)

# Programs that use the engine.
add_subdirectory(demo)
add_subdirectory(examples/graphics_only)
add_subdirectory(examples/small_game)

# What "cmake --install" puts in a release: the demo, and the engine ready to link.
if(STRYKER_ENGINE_RELEASE)
    install(TARGETS stryker_engine RUNTIME DESTINATION .)
    install(FILES ${SDL2_DLL} LICENSE release/README.txt DESTINATION .)
    install(FILES third_party/SDL2/LICENSE.txt DESTINATION . RENAME SDL2_LICENSE.txt)
    install(DIRECTORY third_party/SDL2/include/SDL2 DESTINATION include)
    install(FILES third_party/SDL2/lib/libSDL2.dll.a DESTINATION lib)
    install(FILES assets/test_car.obj assets/test_car.mtl assets/test_car.bmp DESTINATION assets)
    foreach(part error maths graphics basic_drawing sun_light smoke sparks camera follow_camera
            collision vehicle engine_sound car_sounds input model image)
        install(TARGETS stryker_engine_${part} ARCHIVE DESTINATION lib)
        file(GLOB part_headers ${CMAKE_SOURCE_DIR}/engine/${part}/stk_*.h)
        install(FILES ${part_headers} DESTINATION include)
    endforeach()
endif()
