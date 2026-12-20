set(NAME syncy-client)

add_executable(${NAME} main.cpp client.cpp)
target_link_libraries(${NAME} PRIVATE utils)

add_subdirectory(test)
