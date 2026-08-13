cmake_minimum_required(VERSION 4.3)
project(MDPVI)

set(CMAKE_CXX_STANDARD 11)
set(_3PARTY ${CMAKE_CURRENT_SOURCE_DIR}/thirdParty)

add_executable(MDPVI
        src/Main.cpp)

target_compile_options(MDPVI PRIVATE
        -O3
        -ffast-math
)

target_include_directories(MDPVI PRIVATE
        ${_3PARTY}/SDL3-3.4.14/include
)

if (UNIX)
    target_link_libraries(MDPVI PRIVATE
            ${_3PARTY}/SDL3-3.4.14/build/libSDL3.a
            vulkan
    )
endif()

if(MINGW)
    target_include_directories(MDPVI PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/mingw-vulkan)

    target_link_options(MDPVI PRIVATE -static)

    target_link_libraries(MDPVI PRIVATE
            ${_3PARTY}/SDL3-3.4.14/mingw-build/libSDL3.a
            ${CMAKE_CURRENT_SOURCE_DIR}/mingw-vulkan/libvulkan-1.dll.a

            setupapi
            winmm
            imm32
            version
    )
endif()

set_target_properties(MDPVI PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/"
)
