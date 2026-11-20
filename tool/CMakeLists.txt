cmake_minimum_required(VERSION 3.20)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(safa_tool)

file(GLOB DEMO_SOURCES
        src/h/*.h
        src/cpp/*.cpp)

add_executable(${PROJECT_NAME} ${DEMO_SOURCES})