cmake_minimum_required(VERSION 4.2)
project(azul_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
        pcg32
        GIT_REPOSITORY https://github.com/wjakob/pcg32.git
        GIT_TAG master
)
FetchContent_MakeAvailable(pcg32)

find_package(pybind11 CONFIG REQUIRED)

pybind11_add_module(_azul_engine src/bindings.cpp src/azul_engine.cpp src/mcts.cpp)
target_include_directories(_azul_engine PRIVATE ${pcg32_SOURCE_DIR})

if (DEFINED SKBUILD)
    install(TARGETS _azul_engine LIBRARY DESTINATION azul_engine)
endif ()