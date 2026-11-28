cmake_minimum_required(VERSION 3.20)

project(
  roy_engine
  VERSION 0.1.0
  DESCRIPTION "Portable C++20 engine foundation for Roy'Swap"
  LANGUAGES C CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ROY_ENGINE_BUILD_TESTS "Build portable engine tests" ON)
option(ROY_ENGINE_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)

if(MSVC)
  add_compile_options(/W4)
  if(ROY_ENGINE_WARNINGS_AS_ERRORS)
    add_compile_options(/WX)
  endif()
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
  if(ROY_ENGINE_WARNINGS_AS_ERRORS)
    add_compile_options(-Werror)
  endif()
endif()

add_subdirectory(engine)

if(ROY_ENGINE_BUILD_TESTS)
  enable_testing()
  add_subdirectory(engine/tests)
endif()
