include(FetchContent)

FetchContent_Declare(Catch2
  URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.8.0.tar.gz
  URL_HASH SHA256=1ab2de20460d4641553addfdfe6acd4109d871d5531f8f519a52ea4926303087
  SYSTEM)
FetchContent_MakeAvailable(Catch2)

list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)

add_executable(firnline_tests
  assess_test.cpp
  caaml_test.cpp
  chart_test.cpp
  check_test.cpp
  cli_output_test.cpp
  cli_pit_test.cpp
  cli_terrain_test.cpp
  cli_test.cpp
  density_test.cpp
  edges_test.cpp
  examples_test.cpp
  field_tests_test.cpp
  grain_test.cpp
  hardness_test.cpp
  heat_test.cpp
  json_test.cpp
  lemons_test.cpp
  load_test.cpp
  pcm_test.cpp
  pit_reader_test.cpp
  profile_test.cpp
  properties_test.cpp
  ram_test.cpp
  rating_test.cpp
  readme_test.cpp
  runout_test.cpp
  settle_test.cpp
  size_test.cpp
  skier_test.cpp
  station_test.cpp
  summary_test.cpp
  table_test.cpp
  text_test.cpp
  thermal_test.cpp
  track_test.cpp
  tridiagonal_test.cpp
  weather_test.cpp
  wet_test.cpp)
target_link_libraries(firnline_tests PRIVATE firnline::cli Catch2::Catch2WithMain)
target_include_directories(firnline_tests PRIVATE ${PROJECT_SOURCE_DIR}/src/cli)
target_compile_definitions(firnline_tests PRIVATE FIRNLINE_EXAMPLES="${PROJECT_SOURCE_DIR}/examples")
firnline_warnings(firnline_tests)
firnline_coverage(firnline_tests)
firnline_sanitize(firnline_tests)

catch_discover_tests(firnline_tests)
