cmake_minimum_required(VERSION 3.25)

project(firnline
  VERSION 0.2.0
  DESCRIPTION "Snow pit profiles and avalanche stability"
  LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(FIRNLINE_BUILD_TESTS "Build the test suite" ${PROJECT_IS_TOP_LEVEL})
option(FIRNLINE_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

include(cmake/Warnings.cmake)
include(cmake/Coverage.cmake)
include(cmake/Sanitizers.cmake)
include(GNUInstallDirs)

add_library(firnline_core
  src/assess.cpp
  src/caaml.cpp
  src/chart.cpp
  src/check.cpp
  src/density.cpp
  src/field_tests.cpp
  src/grain.cpp
  src/hardness.cpp
  src/heat.cpp
  src/json.cpp
  src/layer.cpp
  src/lemons.cpp
  src/lines.cpp
  src/load.cpp
  src/pcm.cpp
  src/pit_reader.cpp
  src/profile.cpp
  src/ram.cpp
  src/rating.cpp
  src/runout.cpp
  src/settle.cpp
  src/size.cpp
  src/skier.cpp
  src/station.cpp
  src/summary.cpp
  src/table.cpp
  src/terrain.cpp
  src/text.cpp
  src/thermal.cpp
  src/track.cpp
  src/tridiagonal.cpp
  src/weather.cpp
  src/wet.cpp
  src/wetness.cpp)
add_library(firnline::core ALIAS firnline_core)
configure_file(cmake/templates/version.hpp.in ${PROJECT_BINARY_DIR}/generated/firnline/version.hpp
  @ONLY)
target_include_directories(firnline_core PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<BUILD_INTERFACE:${PROJECT_BINARY_DIR}/generated>
  $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
target_compile_features(firnline_core PUBLIC cxx_std_20)
firnline_warnings(firnline_core)
firnline_coverage(firnline_core)
firnline_sanitize(firnline_core)

add_library(firnline_cli
  src/cli/args.cpp
  src/cli/caaml_command.cpp
  src/cli/chart_command.cpp
  src/cli/check_command.cpp
  src/cli/cli.cpp
  src/cli/common.cpp
  src/cli/lemons_command.cpp
  src/cli/load_command.cpp
  src/cli/pcm_command.cpp
  src/cli/profile_command.cpp
  src/cli/ram_command.cpp
  src/cli/runout_command.cpp
  src/cli/settle_command.cpp
  src/cli/size_command.cpp
  src/cli/skier_command.cpp
  src/cli/stability_command.cpp
  src/cli/station_command.cpp
  src/cli/temperature_command.cpp
  src/cli/tests_command.cpp
  src/cli/thermal_command.cpp
  src/cli/track_command.cpp
  src/cli/wet_command.cpp)
add_library(firnline::cli ALIAS firnline_cli)
target_link_libraries(firnline_cli PUBLIC firnline::core)
firnline_warnings(firnline_cli)
firnline_coverage(firnline_cli)
firnline_sanitize(firnline_cli)

add_executable(firnline src/cli/main.cpp)
target_link_libraries(firnline PRIVATE firnline::cli)
firnline_warnings(firnline)
firnline_coverage(firnline)
firnline_sanitize(firnline)

install(TARGETS firnline RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(TARGETS firnline_core EXPORT firnlineTargets
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY include/firnline DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES ${PROJECT_BINARY_DIR}/generated/firnline/version.hpp
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/firnline)
install(EXPORT firnlineTargets NAMESPACE firnline:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/firnline)
install(FILES cmake/firnlineConfig.cmake DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/firnline)

if(FIRNLINE_BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()
