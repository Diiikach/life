cmake_minimum_required(VERSION 3.10)
project(PixelCanvas)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SDL2 REQUIRED)
find_package(SDL2_ttf REQUIRED)


include_directories(${SDL2_INCLUDE_DIRS})
include_directories(${CMAKE_SOURCE_DIR}/src)

set(SOURCES
    src/main.cpp
    src/Canvas.cpp
    src/Field.cpp
    src/Logger.cpp
    src/Params.cpp
)

add_executable(PixelCanvas ${SOURCES})

target_include_directories(PixelCanvas PRIVATE ${SDL2_INCLUDE_DIRS} ${SDL2_TTF_INCLUDE_DIRS})
target_link_libraries(PixelCanvas PRIVATE ${SDL2_LIBRARIES} ${SDL2_TTF_LIBRARIES})


target_include_directories(PixelCanvas PRIVATE /opt/homebrew/include)
target_link_directories(PixelCanvas PRIVATE /opt/homebrew/lib)
target_link_libraries(PixelCanvas PRIVATE SDL2 SDL2_ttf)
set_target_properties(PixelCanvas PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)


