# Base directories
set(BASE_INCLUDE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/includes")
set(BASE_LIB_PATH "${CMAKE_CURRENT_SOURCE_DIR}/libs")

# Debug/Release-specific paths
# if(CMAKE_BUILD_TYPE STREQUAL "Debug")
#     set(BUILD_INCLUDE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/includes/Debug/")
#     set(BUILD_LIB_PATH "${CMAKE_CURRENT_SOURCE_DIR}/libs/LIB_Debug/")
# elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
#     set(BUILD_INCLUDE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/includes/Release/")
#     set(BUILD_LIB_PATH "${CMAKE_CURRENT_SOURCE_DIR}/libs/LIB_Release/")
# endif()

# Add the include directories for the project
include_directories(${BASE_INCLUDE_PATH} ${BUILD_INCLUDE_PATH})

# Add the library directories for linking
link_directories(${BASE_LIB_PATH} ${BUILD_LIB_PATH})

add_executable(${PROJECT_NAME} "main.cpp")