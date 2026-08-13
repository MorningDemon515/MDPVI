cmake_minimum_required(VERSION 4.3)
project(MDPVI)

set(CMAKE_CXX_STANDARD 11)

add_executable(MDPVI main.cpp)


target_link_options(MDPVI PRIVATE -static)

set_target_properties(MDPVI PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/"
)
