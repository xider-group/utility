cmake_minimum_required(VERSION 3.10)

project(utility_package_consumer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(utility CONFIG REQUIRED)

add_executable(utility_package_consumer main.cpp)

target_link_libraries(utility_package_consumer PRIVATE
    utility::utility
)
