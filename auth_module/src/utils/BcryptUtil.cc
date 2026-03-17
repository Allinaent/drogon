#include "utils/BcryptUtil.h"
#include <drogon/drogon.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <sstream>
#include <iomanip>
#include <cstring>

namespace auth_module {
namespace utils {

// Base64 编码表
static const char BASE64_CHARS[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

std::string BcryptUtil::base64Encode(const unsigned char* data, size_t length) {
    std::string encoded;
    encoded.reserve(((length + 2) / 3) * 4);

    for (size_t i = 0; i < length; i += 3) {
        unsigned char b1 = data[i];
        unsigned char b2 = (i + 1 < length) ? data[i + 1] : 0;
        unsigned char b3 = (i + 2 < length) ? data[i + 2] : 0;

        unsigned char c1 = b1 >> 2;
        unsigned char c2 = ((b1 & 0x03) << 4) | (b2 >> 4);
        unsigned char c3 = ((b2 & 0x0F) << 2) | (b3 >> 6);
        unsigned char c4 = b3 & 0x3F;

        encoded += BASE64_CHARS[c1];
        encoded += BASE64_CHARS[c2];
        encoded += (i + 1 < length) ? BASE64_CHARS[c3] : '=';
        encoded += (i + 2 < length) ? BASE64_CHARS[c4] : '=';
    }

    return encoded;
}

std::string BcryptUtil::base64Decode(const std::string& encoded) {
    std::string decoded;
    decoded.reserve((encoded.length() * 3) / 4);

    auto getValue = [](char c) -> int {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '+') return 62;
        if (c == '/') return 63;
        return -1;
    };

    for (size_t i = 0; i < encoded.length(); i += 4) {
        if (encoded[i] == '=') break;

        int c1 = getValue(encoded[i]);
        int c2 = getValue(encoded[i + 1]);
        int c3 = (encoded[i + 2] != '=') ? getValue(encoded[i + 2]) : 0;
        int c4 = (encoded[i + 3] != '=') ? getValue(encoded[i + 3]) : 0;

        decoded += static_cast<char>((c1 << 2) | ((c2 >> 4) & 0x03));
        if (encoded[i + 2] != '=') {
            decoded += static_cast<char>(((c2 & 0x0F) << 4) | ((c3 >> 2) & 0x0F));
        }
        if (encoded[i + 3] != '=') {
            decoded += static_cast<char>(((c3 & 0x03) << 6) | c4);
        }
    }

    return decoded;
}

std::string BcryptUtil::hashPassword(const std::string& password, int workFactor) {
    // 生成随机盐值 (16字节)
    unsigned char salt[16];
    if (RAND_bytes(salt, sizeof(salt)) != 1) {
        LOG_ERROR << "Failed to generate random salt";
        return "";
    }

    // 计算迭代次数: 2^workFactor
    int iterations = 1 << workFactor;

    // 使用 PBKDF2 风格的迭代哈希
    std::string hash = pbkdf2Hash(password, std::string(reinterpret_cast<char*>(salt), 16), iterations);

    // 格式: $2b$cost$salt$hash
    std::ostringstream result;
    result << "$2b$" << std::setw(2) << std::setfill('0') << workFactor << "$";
    result << base64Encode(salt, 16) << "$";
    result << base64Encode(reinterpret_cast<const unsigned char*>(hash.c_str()), hash.length());

    return result.str();
}

bool BcryptUtil::verifyPassword(const std::string& password, const std::string& hash) {
    // 解析哈希字符串
    if (hash.length() < 10 || hash.substr(0, 4) != "$2b$") {
        LOG_ERROR << "Invalid hash format";
        return false;
    }

    // 提取工作因子
    size_t costEnd = hash.find('$', 4);
    if (costEnd == std::string::npos || costEnd > 7) {
        LOG_ERROR << "Invalid cost factor";
        return false;
    }

    int workFactor;
    try {
        workFactor = std::stoi(hash.substr(4, costEnd - 4));
    } catch (...) {
        LOG_ERROR << "Failed to parse work factor";
        return false;
    }

    // 提取盐值和哈希部分
    size_t saltEnd = hash.find('$', costEnd + 1);
    if (saltEnd == std::string::npos) {
        LOG_ERROR << "Invalid hash structure";
        return false;
    }

    std::string saltBase64 = hash.substr(costEnd + 1, saltEnd - costEnd - 1);
    std::string storedHashBase64 = hash.substr(saltEnd + 1);

    // 解码盐值
    std::string salt = base64Decode(saltBase64);
    if (salt.length() != 16) {
        LOG_ERROR << "Invalid salt length: " << salt.length();
        return false;
    }

    // 重新计算哈希
    int iterations = 1 << workFactor;
    std::string newHash = pbkdf2Hash(password, salt, iterations);
    std::string newHashBase64 = base64Encode(reinterpret_cast<const unsigned char*>(newHash.c_str()), newHash.length());

    // 安全比较
    if (storedHashBase64.length() != newHashBase64.length()) {
        return false;
    }

    volatile int result = 0;
    for (size_t i = 0; i < storedHashBase64.length(); ++i) {
        result |= (storedHashBase64[i] ^ newHashBase64[i]);
    }

    return result == 0;
}

std::string BcryptUtil::pbkdf2Hash(const std::string& password, const std::string& salt, int iterations) {
    // 简化的 PBKDF2 实现使用 SHA256
    unsigned char hash[32];  // SHA256 输出长度
    unsigned int hashLen = 32;

    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx) {
        return "";
    }

    // 初始哈希: SHA256(password + salt)
    EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr);
    EVP_DigestUpdate(ctx, password.c_str(), password.length());
    EVP_DigestUpdate(ctx, salt.c_str(), salt.length());
    EVP_DigestFinal_ex(ctx, hash, &hashLen);
    EVP_MD_CTX_free(ctx);

    // 后续迭代: SHA256(hash + salt)
    for (int i = 1; i < iterations; ++i) {
        ctx = EVP_MD_CTX_new();
        if (!ctx) break;

        EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr);
        EVP_DigestUpdate(ctx, hash, hashLen);
        EVP_DigestUpdate(ctx, salt.c_str(), salt.length());
        EVP_DigestFinal_ex(ctx, hash, &hashLen);
        EVP_MD_CTX_free(ctx);
    }

    return std::string(reinterpret_cast<char*>(hash), hashLen);
}

} // namespace utils
} // namespace auth_module
