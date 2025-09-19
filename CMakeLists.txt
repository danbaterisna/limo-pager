cmake_minimum_required (VERSION 3.28...4.0)

project (span_viewer VERSION 1.0
                     DESCRIPTION "Basic pager with fold support"
                     LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --- Fetch FTXUI --------------------------------------------------------------
include(FetchContent)

set(FETCHCONTENT_UPDATES_DISCONNECTED ON)
set(FETCHCONTENT_QUIET OFF)

FetchContent_Declare(ftxui
  GIT_REPOSITORY https://github.com/arthursonzogni/ftxui.git
  GIT_TAG        v5.0.0
  GIT_PROGRESS   TRUE
  GIT_SHALLOW    TRUE
  EXCLUDE_FROM_ALL
)
FetchContent_MakeAvailable(ftxui)

# --- Fetch Google Test --------------------------------------------------------

include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.zip
)

# ------------------------------------------------------------------------------
# For Windows: Prevent overriding the parent project's compiler/linker settings
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(sviewer src/main.cpp)

target_sources(sviewer PUBLIC FILE_SET CXX_MODULES FILES 
  src/viewer.cpp 
  src/ui.cpp 
  src/org_parser.cpp 
  src/folding.cpp
  src/virtual_locations.cpp
  src/file.cpp
  src/event_helper.cpp
  src/config.cpp
  src/virtual_text.cpp
)

target_include_directories(sviewer PRIVATE src)

target_compile_features(sviewer PUBLIC cxx_std_23)

target_link_libraries(sviewer
  PRIVATE ftxui::screen
  PRIVATE ftxui::dom
  PRIVATE ftxui::component  # Not needed fohis example.
)

enable_testing()

add_executable(test_runner)

target_link_libraries(
  test_runner
  GTest::gtest_main
  gmock
)

include(GoogleTest)
gtest_discover_tests(test_runner)


target_sources(test_runner PRIVATE FILE_SET CXX_MODULES FILES src/viewer.cpp src/org_parser.cpp src/folding.cpp src/virtual_locations.cpp src/file.cpp src/config.cpp src/virtual_text.cpp)
target_sources(test_runner PRIVATE src/viewer_test.cpp src/org_parser_test.cpp src/viewer_fold_test.cpp)
target_compile_features(test_runner PUBLIC cxx_std_23)
