cmake_minimum_required(VERSION 3.25)

project(firnline
  VERSION 0.1.0
  DESCRIPTION "Snow pit profiles and avalanche stability"
  LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(FIRNLINE_BUILD_TESTS "Build the test suite" ${PROJECT_IS_TOP_LEVEL})
option(FIRNLINE_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

include(cmake/Warnings.cmake)

add_library(firnline_core
  src/grain.cpp
  src/hardness.cpp
  src/layer.cpp
  src/pit_reader.cpp
  src/profile.cpp
  src/text.cpp
  src/wetness.cpp)
add_library(firnline::core ALIAS firnline_core)
target_include_directories(firnline_core PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_features(firnline_core PUBLIC cxx_std_20)
firnline_warnings(firnline_core)

if(FIRNLINE_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
