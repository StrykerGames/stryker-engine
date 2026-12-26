add_library(stryker_engine_error STATIC error.c)
target_include_directories(stryker_engine_error PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
