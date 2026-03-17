cmake_minimum_required(VERSION 3.5)
project(auth_jwt CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

aux_source_directory(src SRC_DIR)
aux_source_directory(src/controllers CTL_SRC)
aux_source_directory(src/middleware MID_SRC)

add_executable(auth_jwt_server
    src/main.cc
    ${CTL_SRC}
    ${MID_SRC}
    src/User.cc
    src/JwtUtil.cc
    src/CryptoUtil.cc
)

add_executable(auth_jwt_client
    src/client.cc
)

set(BUILD_DOC OFF CACHE INTERNAL "")
set(BUILD_CTL OFF CACHE INTERNAL "")
set(BUILD_TESTS OFF CACHE INTERNAL "")
add_subdirectory(/Users/edy/work/drogon ${CMAKE_BINARY_DIR}/drogon)

target_include_directories(auth_jwt_server
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_include_directories(auth_jwt_client
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(auth_jwt_server PRIVATE drogon)
target_link_libraries(auth_jwt_client PRIVATE drogon)
