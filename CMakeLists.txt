cmake_minimum_required(VERSION 3.16)
project(RoverFleetMAPF VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

add_library(roverfleet_core STATIC
    src/Chassis.cpp
    src/Terrain.cpp
    src/Rover.cpp
    src/GridMap.cpp
    src/PathPlanner.cpp
    src/MapfSolver.cpp
    src/Simulation.cpp
    src/Benchmark.cpp
    src/HttpServer.cpp
)

target_include_directories(roverfleet_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if(MSVC)
    target_compile_options(roverfleet_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(roverfleet_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(WIN32)
    target_link_libraries(roverfleet_core PUBLIC ws2_32)
endif()

add_executable(roverfleet src/main.cpp)
target_link_libraries(roverfleet PRIVATE roverfleet_core)
if(MSVC)
    target_compile_options(roverfleet PRIVATE /W4 /utf-8)
else()
    target_compile_options(roverfleet PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_executable(roverfleet_tests tests/test_suite.cpp)
target_link_libraries(roverfleet_tests PRIVATE roverfleet_core)
if(MSVC)
    target_compile_options(roverfleet_tests PRIVATE /W4 /utf-8)
else()
    target_compile_options(roverfleet_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME RoverFleetTests COMMAND roverfleet_tests)
