cmake_minimum_required(VERSION 3.14)
project(media_scanner LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(media_scanner
    src/main.cpp
    src/media_scanner.cpp
    src/json_builder.cpp
    src/http_server.cpp
)

target_include_directories(media_scanner PRIVATE src)

if(UNIX AND NOT APPLE)
    target_link_libraries(media_scanner PRIVATE pthread)
endif()
