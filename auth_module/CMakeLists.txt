cmake_minimum_required(VERSION 3.16)
project(auth_module VERSION 1.0.0 LANGUAGES CXX)

# C++20 标准
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 查找依赖包
find_package(OpenSSL REQUIRED)

# Drogon 路径 - 使用本地源码
set(DROGON_ROOT ${CMAKE_SOURCE_DIR}/..)
set(DROGON_BUILD ${DROGON_ROOT}/build)

# 包含目录
include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${DROGON_ROOT}/lib/inc
    ${DROGON_ROOT}/trantor
    ${DROGON_ROOT}/orm_lib/inc
    ${DROGON_ROOT}/nosql_lib/redis/inc
    ${DROGON_BUILD}/exports
    ${DROGON_BUILD}/trantor/exports
    ${OPENSSL_INCLUDE_DIR}
)

# 查找 JsonCpp
find_package(PkgConfig)
if(PkgConfig_FOUND)
    pkg_check_modules(JSONCPP jsoncpp)
endif()

if(NOT JSONCPP_FOUND)
    find_path(JSONCPP_INCLUDE_DIR json/json.h
        PATHS /usr/include /usr/local/include /opt/homebrew/include)
    find_library(JSONCPP_LIBRARY jsoncpp
        PATHS /usr/lib /usr/local/lib /opt/homebrew/lib)
    if(JSONCPP_INCLUDE_DIR AND JSONCPP_LIBRARY)
        set(JSONCPP_FOUND TRUE)
        set(JSONCPP_INCLUDE_DIRS ${JSONCPP_INCLUDE_DIR})
        set(JSONCPP_LIBRARIES ${JSONCPP_LIBRARY})
    endif()
endif()

if(NOT JSONCPP_FOUND)
    message(FATAL_ERROR "JsonCpp not found")
endif()

include_directories(${JSONCPP_INCLUDE_DIRS})

# 查找其他依赖
find_library(CARES_LIB cares PATHS /usr/lib /usr/local/lib /opt/homebrew/lib)
find_library(ZLIB_LIB z PATHS /usr/lib /usr/local/lib /opt/homebrew/lib)

# 可选的 brotli 库
find_library(BROTLIENC_LIB brotlienc PATHS /usr/lib /usr/local/lib /opt/homebrew/lib)
find_library(BROTLIDEC_LIB brotlidec PATHS /usr/lib /usr/local/lib /opt/homebrew/lib)

# 源文件
set(SOURCES
    src/main.cc
    src/controllers/AuthController.cc
    src/middleware/JwtMiddleware.cc
    src/utils/JwtUtil.cc
    src/utils/BcryptUtil.cc
    src/utils/ResponseUtil.cc
    src/models/User.cc
    src/models/UserRepository.cc
)

# 创建可执行文件
add_executable(${PROJECT_NAME} ${SOURCES})

# 链接库
set(LINK_LIBRARIES
    ${DROGON_BUILD}/libdrogon.a
    ${DROGON_BUILD}/trantor/libtrantor.a
    OpenSSL::SSL
    OpenSSL::Crypto
    ${JSONCPP_LIBRARIES}
    ${CARES_LIB}
    ${ZLIB_LIB}
    sqlite3
    pthread
    dl
)

if(BROTLIENC_LIB)
    list(APPEND LINK_LIBRARIES ${BROTLIENC_LIB})
endif()
if(BROTLIDEC_LIB)
    list(APPEND LINK_LIBRARIES ${BROTLIDEC_LIB})
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE ${LINK_LIBRARIES})

# macOS 特定库
if(APPLE)
    find_library(COREFOUNDATION_LIB CoreFoundation)
    find_library(COCOA_LIB Cocoa)
    target_link_libraries(${PROJECT_NAME} PRIVATE
        ${COREFOUNDATION_LIB}
        ${COCOA_LIB}
    )
endif()

# 编译选项
target_compile_options(${PROJECT_NAME} PRIVATE
    -Wall
    -Wextra
    $<$<CONFIG:Debug>:-g -O0>
    $<$<CONFIG:Release>:-O3>
)

# 安装目标
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION bin
)

install(FILES config.json
    DESTINATION etc/${PROJECT_NAME}
)

file(MAKE_DIRECTORY ${CMAKE_SOURCE_DIR}/certs)

message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Drogon root: ${DROGON_ROOT}")
message(STATUS "Drogon build: ${DROGON_BUILD}")
message(STATUS "OpenSSL version: ${OPENSSL_VERSION}")
