find_library(DPP_LIBRARY dpp REQUIRED)
find_package(PostgreSQL REQUIRED)

add_executable(${PROJECT_NAME} main.cpp)

target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/libs/fluxer"
    "${CMAKE_SOURCE_DIR}/libs/ormpp"
    "${CMAKE_SOURCE_DIR}/libs/ormpp/ormpp"
)
target_compile_options(${PROJECT_NAME} PRIVATE -w)
target_compile_definitions(${PROJECT_NAME} PRIVATE ORMPP_ENABLE_PG)
target_link_libraries(${PROJECT_NAME} PRIVATE ${DPP_LIBRARY} PostgreSQL::PostgreSQL ixwebsocket cpr::cpr)