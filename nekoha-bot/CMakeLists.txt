cmake_minimum_required(VERSION 3.15)

# enter your project name/application output name
project(nekoha-bot LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_SCAN_FOR_MODULES ON)

# STATIC LIB, you are a stupid fuck if u dont
option(USE_STATIC_LIB "Use static library" ON)

set(USE_TLS ON)
add_subdirectory(libs/IXWebSocket)

# Project-specific CMakeLists.txt
add_subdirectory(src)