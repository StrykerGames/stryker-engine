# Stryker Engine

A small 3D engine in plain C for arcade racing games. It is a set of separate parts: take the ones you want and write the rest yourself. There is no editor, no scene format and no main loop to fit into. Your program owns the window, the loop and the timing.

**This is an early version (0.1.0).** Functions may still change between versions.

## Download

[Get the latest release](https://github.com/StrykerGames/stryker-engine/releases/latest), unzip the whole folder and open `stryker_engine.exe` to try the demo. There is nothing to install.

The same download has the ready-built libraries and headers, for making your own game with clang from LLVM-MinGW. Its `README.txt` explains how.

It runs on 64-bit Windows with a graphics card that supports OpenGL 3.3. It has only been built with clang from LLVM-MinGW.

## Build it from source

You need clang, CMake 3.20 or newer, and Ninja. SDL2 is included. To install the tools, run these and then open a new terminal:

```powershell
winget install MartinStorsjo.LLVM-MinGW.UCRT
winget install Kitware.CMake
winget install Ninja-build.Ninja
```

Then, in the project folder:

```powershell
cmake -G Ninja -B build -DCMAKE_C_COMPILER=clang
cmake --build build
```

This makes three programs in `build`:

| Program | Shows |
|---|---|
| `stryker_engine.exe` | The demo: every part together, with sound, walls, drifting, smoke and sparks |
| `small_game.exe` | A complete small game in one file. **Start here:** [examples/small_game/main.c](examples/small_game/main.c) |
| `graphics_only.exe` | The graphics core alone, with its own vertex format and shader |

Drive with a gamepad: right trigger to go, left trigger to brake and reverse, left stick to steer. W, S, A and D work too. In the demo, brake while steering above 40 mph to drift, and press Start (or Enter) to go back to the start.

## The parts

Each folder in `engine` is one library, called `stryker_engine_` and then the folder name. Its header explains every function.

| Part | What it does | Also needs |
|---|---|---|
| `error` | Holds the reason something failed | |
| `maths` | Vectors, matrices, and mph and feet to metres | |
| `graphics` | The graphics core: meshes, textures, shaders and drawing | `error` |
| `basic_drawing` | Plain textured meshes, a ground grid and box outlines | `graphics`, `maths` |
| `sun_light` | Meshes lit by a sun, with shiny materials | `graphics`, `maths` |
| `smoke` | Soft puffs of smoke | `graphics`, `maths` |
| `sparks` | Flying, bouncing sparks | `graphics`, `maths` |
| `camera` | A camera position and direction | `maths` |
| `follow_camera` | A camera that follows a car | `camera`, `maths` |
| `collision` | Whether boxes touch, and whether a line meets a box | `maths` |
| `vehicle` | Arcade driving and drifting | `maths` |
| `engine_sound` | Makes the sound of a car engine | `maths` |
| `car_sounds` | Makes tyre squeal and crash sounds | |
| `input` | Gamepad, with the keyboard as a fallback | SDL2 |
| `model` | Loads OBJ models and their MTL materials | `error`, `maths` |
| `image` | Loads BMP images | `error`, SDL2 |

The sound parts only fill in sound samples. Playing them is up to you; [demo/car_audio.c](demo/car_audio.c) does it with SDL2.

## Use it in your own project

Copy the `engine` folder into your project, for example as `stryker_engine/engine`. Then list the parts you want and the ones those need:

```cmake
cmake_minimum_required(VERSION 3.20)
project(my_game C)
set(CMAKE_C_STANDARD 17)

foreach(part error maths graphics sun_light vehicle)
    add_subdirectory(stryker_engine/engine/${part})
endforeach()

add_executable(my_game main.c)
target_link_libraries(my_game PRIVATE stryker_engine_sun_light stryker_engine_vehicle)
```

`input` and `image` also need a CMake target called `SDL2::SDL2`, which `find_package(SDL2)` provides. The graphics parts do not care which library opens the window. They only need an OpenGL 3.3 context and a function that looks up OpenGL functions by name, such as `SDL_GL_GetProcAddress`.

## Rules that apply everywhere

- **Names:** functions start with `stk_`, types with `Stk` and constants with `STK_`.
- **Units:** positions are in metres, speeds in metres per second and angles in radians. Settings use what their names say, such as `top_speed_mph` or `turn_radius_feet`. `stk_units.h` converts between them.
- **Directions:** x is right, y is up and forward is negative z. Turning left is positive.
- **Matrices:** `stk_mat4_multiply(last, first)` does its second argument first.
- **Settings:** fill in the ones you need by name. Anything left out is 0, and the header says which must be above 0.
- **Memory:** whatever you create, load or start, you must delete, free or stop. If a call fails, there is nothing to clean up from it.
- **Updates:** call the update functions with the same time step every time, such as 1/60 of a second, so the game plays the same on every PC.

## When something fails

Functions that can fail return false and explain why in a `StkError`. The engine never prints anything itself.

```c
StkError error = { 0 };
StkModel model;
if (!stk_model_load_obj(&model, "car.obj", &error)) {
    show_message(error.text); /* Your own function. */
}
```

Pass `NULL` instead if the reason does not matter. If the OBJ file loads but its MTL file is missing, the call still returns true, and the text holds a warning.

## Models

Models are OBJ files where 1 unit is 1 metre, y is up and the car's nose points to negative z.

- **Blender:** when exporting, set Forward Axis to Z if the car's nose points along negative y in Blender, and keep Up Axis as Y.
- **Wheels:** in the demo, make each wheel its own object with a name starting with `wheel`. It then rolls, and the front ones steer.
- **Try your own:** run `./build/stryker_engine.exe path/to/car.obj`. The demo draws it in its material colours, without an image.

## Write your own graphics plugin

A plugin is ordinary C code that uses `stk_graphics.h`. It needs no registration.

- To draw something solid, make a mesh and a shader and call `stk_graphics_draw`. [sun_light.c](engine/sun_light/sun_light.c) is an example.
- For anything else, such as see-through effects, make your own OpenGL calls. Every id in the core is a normal OpenGL id. [smoke.c](engine/smoke/smoke.c) is an example.
- `stk_graphics_draw` sets the OpenGL settings listed beside it in the header, so you can leave those changed. Put anything else back.

## Make a release

This makes a `stryker-engine` folder that works on other 64-bit Windows PCs. It holds the demo, the ready-built libraries and their headers.

```powershell
cmake -G Ninja -B build-release -DCMAKE_C_COMPILER=clang -DCMAKE_BUILD_TYPE=Release -DSTRYKER_ENGINE_RELEASE=ON
cmake --build build-release
cmake --install build-release --prefix stryker-engine
```

GitHub does this by itself. When a new version number in `CMakeLists.txt` is pushed to `main`, it builds that version and publishes it with a zip. Change the number in `release/README.txt` too.

## What it does not do yet

There are no shadows, text, menus, traffic or saved games, and no see-through materials on models. Collision is with boxes only.

## Licence

Stryker Engine uses the [MIT licence](LICENSE), copyright StrykerGames. You can use it in anything, including games you sell, as long as you keep the copyright and licence text with it.

SDL2, in `third_party/SDL2`, is not ours. It keeps its own [zlib licence](third_party/SDL2/LICENSE.txt).
