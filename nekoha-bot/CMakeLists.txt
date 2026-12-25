cmake_minimum_required(VERSION 3.15)

# enter your project name/application output name
project(nekoha-bot LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

# STATIC LIB, you are a stupid fuck if u dont
option(USE_STATIC_LIB "Use static library" ON)

set(USE_TLS ON)
add_subdirectory(libs/IXWebSocket)

set(CPR_USE_SYSTEM_CURL ON)
set(BUILD_SHARED_LIBS OFF)
add_subdirectory(libs/cpr)

# Project-specific CMakeLists.txt
add_subdirectory(src)