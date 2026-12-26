STRYKER ENGINE 0.1.0 (early version)
A small 3D engine in plain C for arcade racing games.
https://github.com/StrykerGames/stryker-engine


TRY THE DEMO

Unzip the whole folder, then open stryker_engine.exe.
It needs 64-bit Windows 10 or 11 and a graphics card with OpenGL 3.3.

  Gamepad: right trigger to go, left trigger to brake and reverse, left stick to steer.
  Keyboard: W, S, A and D.
  Brake while steering above 40 mph to drift. Start or Enter goes back to the start.

Drop an OBJ model onto stryker_engine.exe to drive that instead.


USE THE ENGINE

  include   The engine's headers (stk_*.h), and SDL2's in include\SDL2
  lib       The engine's 16 libraries, and SDL2's

The libraries were built with clang from LLVM-MinGW (64-bit, UCRT). For another compiler,
build the engine from its source code instead. The guide and examples are with the source.

To build the small_game example from the source code against this folder, with clang:

  clang main.c -o small_game.exe -DMODEL_PATH=\"assets/test_car.obj\" -Iinclude -Iinclude/SDL2
    -Llib -lstryker_engine_basic_drawing -lstryker_engine_sun_light
    -lstryker_engine_follow_camera -lstryker_engine_vehicle -lstryker_engine_input
    -lstryker_engine_model -lstryker_engine_graphics -lstryker_engine_maths
    -lstryker_engine_camera -lstryker_engine_error -lSDL2.dll -lopengl32

Put SDL2.dll beside any program you make with it.


LICENCES

Stryker Engine: MIT, in LICENSE. Copyright (c) 2026 StrykerGames.
SDL2 is not ours. It has its own zlib licence, in SDL2_LICENSE.txt.
