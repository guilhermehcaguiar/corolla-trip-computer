cmake_minimum_required(VERSION 3.16.0)

# Pin the C++ standard to C++17 (ADR-001 / AGENTS.md stack).
# The toolchain default may exceed C++17; explicit pin keeps the build honest.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(vehicle_simulator)