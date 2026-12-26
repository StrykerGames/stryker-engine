# Links the graphics core, which brings the small error part with it, and nothing else from the engine.
add_executable(graphics_only main.c)
target_link_libraries(graphics_only PRIVATE stryker_engine_graphics SDL2::SDL2)
