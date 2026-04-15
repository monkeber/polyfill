cmake_minimum_required(VERSION 4.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(polyfill VERSION 1.0.0 LANGUAGES CXX)

find_package(OpenCV REQUIRED)

add_subdirectory(src)
