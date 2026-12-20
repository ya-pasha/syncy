set(NAME utils)

add_library(${NAME} STATIC socket.cpp connection_view.cpp connection.cpp
                           connection_storage.cpp network_api.cpp
                           conversation/request.cpp conversation/response.cpp)

target_include_directories(${NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

add_subdirectory(test)
