cmake_minimum_required(VERSION 3.16)
project(BPTree C)

option(BPT_BUILD_TESTS "Build tests" ON)

add_library(bptree
  src/page.c
)
target_include_directories(bptree
  PUBLIC ${CMAKE_SOURCE_DIR}/src
)
target_compile_features(bptree PUBLIC c_std_11)

if (NOT MSVC)
  target_compile_options(bptree PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

if (CMAKE_BUILD_TYPE STREQUAL "Debug" AND NOT MSVC)
  add_compile_options(-fsanitize=address -fsanitize=undefined)
  add_link_options(-fsanitize=address -fsanitize=undefined)
endif()

include(CTest)
if (BPT_BUILD_TESTS)
  add_executable(test_page tests/test_page.c)
  target_link_libraries(test_page PRIVATE bptree)
  add_test(NAME page COMMAND test_page)
endif()
