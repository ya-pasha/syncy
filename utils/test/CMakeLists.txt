set(GOOGLE_TESTS_LINK https://github.com/google/googletest/archive/refs/tags/v1.18.0.zip)
if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()

find_program(VALGRIND valgrind)

include(FetchContent)
FetchContent_Declare(googletest URL ${GOOGLE_TESTS_LINK})

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

set(NAME syncy-utils-test)

add_executable(${NAME} main.cpp connection_storage_test.cpp
                         request_test.cpp response_test.cpp socket_test.cpp)
target_link_libraries(${NAME} PRIVATE GTest::gtest_main utils)

include(GoogleTest)
gtest_discover_tests(${NAME})

if(VALGRIND)
  add_custom_target(memleak-check-utils ${VALGRIND} --leak-check=yes ${NAME})
endif()
