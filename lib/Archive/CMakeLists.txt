cmake_minimum_required(VERSION 3.20)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(safa_archive)

file(GLOB ARCHIVE_SOURCES 
	src/h/*.h
	src/cpp/*.cpp)

include(FetchContent)

FetchContent_Declare(
  zlib
  GIT_REPOSITORY https://github.com/madler/zlib.git
  GIT_TAG        v1.4
)

set(ZLIB_BUILD_MINIZIP OFF CACHE BOOL "" FORCE)
set(ZLIB_BUILD_SHARED OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(zlib)

add_library(${PROJECT_NAME} STATIC ${ARCHIVE_SOURCES})

target_include_directories(${PROJECT_NAME}
    PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/src/h
    PRIVATE ${zlib_SOURCE_DIR} ${zlib_BINARY_DIR})

target_link_libraries(${PROJECT_NAME} PRIVATE zlibstatic)

