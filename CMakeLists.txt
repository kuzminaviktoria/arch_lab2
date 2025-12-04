cmake_minimum_required(VERSION 3.10)
project(TCPPingPongChat)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Сервер
add_executable(server server.cpp)
target_compile_options(server PRIVATE -Wall -Wextra)
target_link_libraries(server pthread)

# Клиент
add_executable(client client.cpp)
target_compile_options(client PRIVATE -Wall -Wextra)


add_custom_target(run_server
    COMMAND ./server
    DEPENDS server
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

add_custom_target(run_client
    COMMAND ./client
    DEPENDS client
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

message(STATUS "Проект настроен. Для сборки используйте:")
message(STATUS "  mkdir build && cd build && cmake .. && make")
message(STATUS "Для запуска сервера: ./server")
message(STATUS "Для запуска клиента: ./client")