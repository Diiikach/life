cmake_minimum_required(VERSION 3.10)
project(PixelCanvas)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)

include_directories(${SDL2_INCLUDE_DIRS})
include_directories(${CMAKE_SOURCE_DIR}/src)

set(SOURCES
    src/main.cpp
    src/Canvas.cpp
    src/Unit.cpp
    src/Field.cpp
    src/Logger.cpp
    src/Params.cpp
)

add_executable(PixelCanvas ${SOURCES})

target_link_libraries(PixelCanvas ${SDL2_LIBRARIES})

set_target_properties(PixelCanvas PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)


