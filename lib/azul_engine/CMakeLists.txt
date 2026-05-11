cmake_minimum_required(VERSION 4.2)
project(azul_engine LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(pybind11 CONFIG REQUIRED)

pybind11_add_module(_azul_engine src/bindings.cpp src/azul_engine.cpp)

if (DEFINED SKBUILD)
    install(TARGETS _azul_engine LIBRARY DESTINATION azul_engine)
endif ()