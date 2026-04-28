cmake_minimum_required(VERSION 3.10)

project(MiniChat LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_library(minichat_common
    common/Protocol.cpp
    common/SocketUtil.cpp
)

target_include_directories(minichat_common
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

add_executable(chat_server
    server/main.cpp
    server/ChatServer.cpp
    server/UserManager.cpp
    server/MessageRouter.cpp
    server/Logger.cpp
)

target_link_libraries(chat_server
    PRIVATE
        minichat_common
)

add_executable(chat_client
    client/main.cpp
    client/ChatClient.cpp
)

target_link_libraries(chat_client
    PRIVATE
        minichat_common
        Threads::Threads
)
