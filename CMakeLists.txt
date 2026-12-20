cmake_minimum_required(VERSION 3.20)

find_program(CLANG_FORMAT clang-format)

set(PROJECT syncy)
project(${PROJECT} VERSION 1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

if(CMAKE_BUILD_TYPE MATCHES Release)
    add_definitions(-O3 -s)
elseif(CMAKE_BUILD_TYPE MATCHES LIVE_UNITTESTS)
    add_definitions(-O0 -DDEBUG -g -ggdb -DLIVE_UNITTESTS)
else()
    add_definitions(-O0 -DDEBUG -g -ggdb)
endif()

enable_testing()

if(CLANG_FORMAT)
  file(GLOB_RECURSE ALL_SOURCE_FILES *.c *.cpp *.hpp *.h *.cc *.cxx *.hh *.hxx)
  list(FILTER ALL_SOURCE_FILES EXCLUDE REGEX "/(build|third_party|external)/")
  add_custom_target(format ALL ${CLANG_FORMAT} -style=file -i ${ALL_SOURCE_FILES})
endif()

add_subdirectory(utils)
add_subdirectory(server)
add_subdirectory(client)
