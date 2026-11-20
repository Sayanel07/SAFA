cmake_minimum_required(VERSION 3.20)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(Assets)

file(GLOB ASSETS_SOURCES 
	src/h/*.h
	src/cpp/*.cpp)

add_library(${PROJECT_NAME} STATIC ${ASSETS_SOURCES})

target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/h)

target_link_libraries(${PROJECT_NAME} PRIVATE safa_archive)
