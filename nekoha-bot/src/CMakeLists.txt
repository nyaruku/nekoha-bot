find_library(DPP_LIBRARY dpp REQUIRED)
find_package(PostgreSQL REQUIRED)

set(CMAKE_CXX_FLAGS_RELEASE "-O1 -DNDEBUG")

add_executable(${PROJECT_NAME} main.cpp)

target_include_directories(${PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/libs/fluxer"
    "${CMAKE_SOURCE_DIR}/libs/osu"
    "${CMAKE_SOURCE_DIR}/libs/rosu-pp-ffi/include"
    "${CMAKE_SOURCE_DIR}/libs"
    "${CMAKE_SOURCE_DIR}/libs/ormpp"
    "${CMAKE_SOURCE_DIR}/libs/ormpp/ormpp"
)
target_precompile_headers(${PROJECT_NAME} PRIVATE
    <dpp/dpp.h>
    <nlohmann/json.hpp>
    <cpr/cpr.h>
    <ixwebsocket/IXHttpClient.h>
    <ixwebsocket/IXWebSocket.h>
    <dbng.hpp>
    <postgresql.hpp>
)
target_compile_options(${PROJECT_NAME} PRIVATE -w)
target_compile_definitions(${PROJECT_NAME} PRIVATE ORMPP_ENABLE_PG)
target_link_libraries(${PROJECT_NAME} PRIVATE
    ${DPP_LIBRARY}
    PostgreSQL::PostgreSQL
    ixwebsocket
    cpr::cpr
    "${CMAKE_SOURCE_DIR}/libs/rosu-pp-ffi/target/release/librosu_pp_ffi.a"
)