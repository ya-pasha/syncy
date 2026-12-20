set(GOOGLE_TESTS_LINK https://github.com/google/googletest/archive/refs/tags/v1.18.0.zip)
if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()

find_program(VALGRIND valgrind)

include(FetchContent)
FetchContent_Declare(googletest URL ${GOOGLE_TESTS_LINK})

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

set(NAME syncy-server-test)

add_executable(${NAME} main.cpp ../server.cpp)

#if(VALGRIND)
#  add_test(NAME ${NAME}-memcheck
#        COMMAND valgrind
#            --error-exitcode=1
#            --tool=memcheck
#            --leak-check=full
#            $<TARGET_FILE:${NAME}>
#        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
#  )
#endif()

target_link_libraries(${NAME} PRIVATE GTest::gmock GTest::gtest_main utils)

include(GoogleTest)
gtest_discover_tests(${NAME})

if(VALGRIND)
  add_custom_target(memleak-check-server ${VALGRIND} --leak-check=yes ${NAME})
endif()
