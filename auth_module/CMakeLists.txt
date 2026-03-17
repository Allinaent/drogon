cmake_minimum_required(VERSION 3.16)
project(drogon-auth VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(DROGON_SOURCE_DIR "${CMAKE_SOURCE_DIR}/..")

include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/src
    ${DROGON_SOURCE_DIR}/lib/inc
    ${DROGON_SOURCE_DIR}/orm_lib/inc
    ${DROGON_SOURCE_DIR}/nosql_lib/redis/inc
    ${DROGON_SOURCE_DIR}/trantor
)

file(GLOB_RECURSE SOURCES 
    "src/*.cc"
)

file(GLOB_RECURSE HEADERS 
    "include/*.h"
    "src/**/*.h"
)

add_executable(auth_server ${SOURCES} ${HEADERS})

find_package(OpenSSL REQUIRED)
find_package(ZLIB REQUIRED)
find_package(Threads REQUIRED)

add_subdirectory(${DROGON_SOURCE_DIR} ${CMAKE_BINARY_DIR}/drogon_build)

target_link_libraries(auth_server
    drogon
    trantor
    OpenSSL::SSL
    OpenSSL::Crypto
    ZLIB::ZLIB
    Threads::Threads
)

target_compile_options(auth_server PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

set_target_properties(auth_server PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

add_custom_command(TARGET auth_server POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    ${CMAKE_SOURCE_DIR}/config.json
    ${CMAKE_BINARY_DIR}/bin/config.json
)

add_custom_command(TARGET auth_server POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
    ${CMAKE_BINARY_DIR}/bin/certs
)

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
