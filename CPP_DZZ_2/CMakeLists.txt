cmake_minimum_required(VERSION 3.16)
project(PhysCat VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(physcat_core inventory.cpp fleet.cpp)
target_include_directories(physcat_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
add_executable(physcat main.cpp)
target_link_libraries(physcat PRIVATE physcat_core)

function(enable_warnings target)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
  endif()
endfunction()

enable_warnings(physcat_core)
enable_warnings(physcat)

include(CTest)
if(BUILD_TESTING)
  add_executable(fleet_tests tests/fleet_tests.cpp)
  target_link_libraries(fleet_tests PRIVATE physcat_core)
  enable_warnings(fleet_tests)
  add_test(NAME fleet_api COMMAND fleet_tests)
  find_package(Python3 COMPONENTS Interpreter QUIET)
  if(Python3_Interpreter_FOUND)
    add_test(NAME console_commands
      COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/console_tests.py"
              "$<TARGET_FILE:physcat>")
  endif()
endif()
