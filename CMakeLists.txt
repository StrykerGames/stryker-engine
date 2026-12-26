cmake_minimum_required(VERSION 3.20)
project(stryker_engine C)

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

# SDL2 is kept inside the project. SDL2_NO_MWINDOWS keeps the console for printf.
set(SDL2_NO_MWINDOWS ON)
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
