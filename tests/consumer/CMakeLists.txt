cmake_minimum_required(VERSION 3.20)

project(what3words-api-consumer LANGUAGES CXX)

find_package(what3words-api 1.0 CONFIG REQUIRED)

add_executable(what3words-api-consumer main.cpp)
target_link_libraries(what3words-api-consumer PRIVATE what3words::api)
