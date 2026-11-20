cmake_minimum_required(VERSION 3.20)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(AssetEngine)

add_subdirectory(lib)
add_subdirectory(demo)
add_subdirectory(tool)

target_link_libraries(safa_tool PRIVATE safa_archive)

target_link_libraries(demo PRIVATE safa_archive)
target_link_libraries(demo PRIVATE Assets)
