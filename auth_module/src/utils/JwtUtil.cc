#include "utils/JwtUtil.h"
#include <drogon/drogon.h>
#include <openssl/hmac.h>
#include <openssl/evp.h>
#include <openssl/buffer.h>
#include <chrono>

namespace auth_module {
namespace utils {

std::string JwtUtil::generateToken(int userId, const std::string& username, const std::string& secret) {
    // 构建 Payload
    Json::Value payload;
    payload["sub"] = std::to_string(userId);
    payload["username"] = username;
    payload["iat"] = static_cast<int>(getCurrentTimestamp());
    payload["exp"] = static_cast<int>(getCurrentTimestamp() + MAX_TOKEN_AGE);
    payload["jti"] = drogon::utils::getUuid();
    
    // 将 Payload 转换为 JSON 字符串
    Json::StreamWriterBuilder writer;
    std::string payloadStr = Json::writeString(writer, payload);
    
    // Base64URL 编码 Payload
    std::string encodedPayload = base64UrlEncode(payloadStr);
    
    // 构建待签名的数据: header.payload
    std::string dataToSign = std::string(JWT_HEADER) + "." + encodedPayload;
    
    // 计算签名
    std::string signature = hmacSha256(dataToSign, secret);
    std::string encodedSignature = base64UrlEncode(signature);
    
    // 组合最终 Token
    return dataToSign + "." + encodedSignature;
}

bool JwtUtil::verifyToken(const std::string& token, const std::string& secret) {
    // 分割 Token
    size_t firstDot = token.find('.');
    size_t secondDot = token.find('.', firstDot + 1);
    
    if (firstDot == std::string::npos || secondDot == std::string::npos) {
        return false;
    }
    
    std::string header = token.substr(0, firstDot);
    std::string payload = token.substr(firstDot + 1, secondDot - firstDot - 1);
    std::string signature = token.substr(secondDot + 1);
    
    // 验证头部
    if (header != JWT_HEADER) {
        return false;
    }
    
    // 重新计算签名
    std::string dataToSign = header + "." + payload;
    std::string expectedSignature = base64UrlEncode(hmacSha256(dataToSign, secret));
    
    // 比较签名（防止时序攻击）
    if (signature.length() != expectedSignature.length()) {
        return false;
    }
    
    volatile int result = 0;
    for (size_t i = 0; i < signature.length(); ++i) {
        result |= (signature[i] ^ expectedSignature[i]);
    }
    
    if (result != 0) {
        return false;
    }
    
    // 检查是否过期
    return !isTokenExpired(token);
}

Json::Value JwtUtil::parseToken(const std::string& token) {
    size_t firstDot = token.find('.');
    size_t secondDot = token.find('.', firstDot + 1);
    
    if (firstDot == std::string::npos || secondDot == std::string::npos) {
        return Json::Value();
    }
    
    std::string payload = token.substr(firstDot + 1, secondDot - firstDot - 1);
    std::string decodedPayload = base64UrlDecode(payload);
    
    Json::Value root;
    Json::CharReaderBuilder reader;
    std::string errors;
    
    std::istringstream decodedStream(decodedPayload);
    if (!Json::parseFromStream(reader, decodedStream, &root, &errors)) {
        LOG_ERROR << "Failed to parse JWT payload: " << errors;
        return Json::Value();
    }
    
    return root;
}

bool JwtUtil::isTokenExpired(const std::string& token) {
    Json::Value payload = parseToken(token);
    if (!payload.isMember("exp")) {
        return true;
    }
    
    int64_t exp = payload["exp"].asInt64();
    return getCurrentTimestamp() > exp;
}

int JwtUtil::getUserIdFromToken(const std::string& token) {
    Json::Value payload = parseToken(token);
    if (payload.isMember("sub")) {
        return std::stoi(payload["sub"].asString());
    }
    return 0;
}

std::string JwtUtil::getUsernameFromToken(const std::string& token) {
    Json::Value payload = parseToken(token);
    if (payload.isMember("username")) {
        return payload["username"].asString();
    }
    return "";
}

std::string JwtUtil::base64UrlEncode(const std::string& input) {
    // 使用标准 Base64 编码
    BIO* bio = BIO_new(BIO_s_mem());
    BIO* b64 = BIO_new(BIO_f_base64());
    
    BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
    BIO_push(b64, bio);
    
    BIO_write(b64, input.c_str(), input.length());
    BIO_flush(b64);
    
    BUF_MEM* bufferPtr;
    BIO_get_mem_ptr(bio, &bufferPtr);
    
    std::string encoded(bufferPtr->data, bufferPtr->length);
    
    BIO_free_all(b64);
    
    // 转换为 Base64URL: 替换 + -> -, / -> _, 移除 =
    for (char& c : encoded) {
        if (c == '+') c = '-';
        else if (c == '/') c = '_';
    }
    
    // 移除填充字符 =
    size_t pos = encoded.find('=');
    if (pos != std::string::npos) {
        encoded.erase(pos);
    }
    
    return encoded;
}

std::string JwtUtil::base64UrlDecode(const std::string& input) {
    std::string encoded = input;
    
    // 转换 Base64URL 到标准 Base64: 替换 - -> +, _ -> /
    for (char& c : encoded) {
        if (c == '-') c = '+';
        else if (c == '_') c = '/';
    }
    
    // 添加填充
    while (encoded.length() % 4 != 0) {
        encoded += '=';
    }
    
    // 解码
    BIO* bio = BIO_new_mem_buf(encoded.c_str(), -1);
    BIO* b64 = BIO_new(BIO_f_base64());
    
    BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
    BIO_push(b64, bio);
    
    std::vector<char> buffer(encoded.length());
    int decodedLength = BIO_read(b64, buffer.data(), buffer.size());
    
    BIO_free_all(b64);
    
    if (decodedLength <= 0) {
        return "";
    }
    
    return std::string(buffer.data(), decodedLength);
}

std::string JwtUtil::hmacSha256(const std::string& data, const std::string& key) {
    unsigned char result[EVP_MAX_MD_SIZE];
    unsigned int resultLen;
    
    HMAC(EVP_sha256(), 
         key.c_str(), key.length(),
         reinterpret_cast<const unsigned char*>(data.c_str()), data.length(),
         result, &resultLen);
    
    return std::string(reinterpret_cast<char*>(result), resultLen);
}

int64_t JwtUtil::getCurrentTimestamp() {
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()
    ).count();
}

} // namespace utils
} // namespace auth_module
