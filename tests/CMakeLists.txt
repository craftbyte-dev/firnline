include(FetchContent)

FetchContent_Declare(Catch2
  URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.8.0.tar.gz
  URL_HASH SHA256=1ab2de20460d4641553addfdfe6acd4109d871d5531f8f519a52ea4926303087
  SYSTEM)
FetchContent_MakeAvailable(Catch2)

list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)

add_executable(firnline_tests
  grain_test.cpp
  hardness_test.cpp
  pit_reader_test.cpp
  profile_test.cpp
  text_test.cpp)
target_link_libraries(firnline_tests PRIVATE firnline::core Catch2::Catch2WithMain)
firnline_warnings(firnline_tests)

catch_discover_tests(firnline_tests)
