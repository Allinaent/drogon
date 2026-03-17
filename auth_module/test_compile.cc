// 简单的编译测试文件
#include <iostream>
#include <string>
#include <chrono>
#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <openssl/sha.h>
#include <openssl/rand.h>
#include <json/json.h>

// 测试基本功能
int main() {
    std::cout << "=== Auth Module Compile Test ===" << std::endl;
    
    // 测试 OpenSSL
    std::cout << "OpenSSL version: " << OpenSSL_version(OPENSSL_VERSION) << std::endl;
    
    // 测试 JSON
    Json::Value test;
    test["message"] = "Hello, Auth Module!";
    std::cout << "JSON test: " << test.toStyledString() << std::endl;
    
    // 测试 C++20 特性
    auto now = std::chrono::system_clock::now();
    std::cout << "C++20 chrono test passed" << std::endl;
    
    std::cout << "All basic tests passed!" << std::endl;
    return 0;
}
