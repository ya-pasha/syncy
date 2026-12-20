set(NAME syncy-server)

add_executable(${NAME} main.cpp server.cpp)
target_link_libraries(${NAME} PRIVATE utils)

add_subdirectory(test)
