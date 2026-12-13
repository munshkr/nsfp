cmake_minimum_required(VERSION 3.16)

project(nsfp VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(CURSES "Use ncurses for keyboard controls" ON)

find_package(SDL3 REQUIRED CONFIG COMPONENTS SDL3)
find_package(PkgConfig REQUIRED)
pkg_check_modules(GME REQUIRED IMPORTED_TARGET libgme)

add_executable(nsfp src/main.cc src/player.cc)
target_compile_options(nsfp PRIVATE -Wall -Wextra)
target_link_libraries(nsfp PRIVATE SDL3::SDL3 PkgConfig::GME)

if(CURSES)
  message(STATUS "Use ncurses")
  set(CURSES_NEED_NCURSES TRUE)
  find_package(Curses REQUIRED)
  target_compile_definitions(nsfp PRIVATE CURSES)
  target_include_directories(nsfp PRIVATE ${CURSES_INCLUDE_DIRS})
  target_link_libraries(nsfp PRIVATE ${CURSES_LIBRARIES})
endif()

install(TARGETS nsfp DESTINATION bin)
