#pragma once

#include <string>
#include <chrono>
#include <json/json.h>

namespace auth_module {
namespace utils {

/**
 * @brief JWT Token 工具类
 * 
 * 提供 JWT Token 的生成、验证和解析功能
 * 使用 HS256 算法进行签名
 */
class JwtUtil {
public:
    // Token 有效期：24小时（秒）
    static constexpr int MAX_TOKEN_AGE = 86400;
    
    // JWT 头部（Base64URL编码）
    static constexpr const char* JWT_HEADER = "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9";
    
    /**
     * @brief 生成 JWT Token
     * 
     * @param userId 用户ID
     * @param username 用户名
     * @param secret 密钥
     * @return std::string JWT Token字符串
     */
    static std::string generateToken(int userId, const std::string& username, const std::string& secret);
    
    /**
     * @brief 验证 JWT Token
     * 
     * @param token JWT Token字符串
     * @param secret 密钥
     * @return bool 验证结果
     */
    static bool verifyToken(const std::string& token, const std::string& secret);
    
    /**
     * @brief 解析 JWT Token 获取 Payload
     * 
     * @param token JWT Token字符串
     * @return Json::Value Token的Payload部分
     */
    static Json::Value parseToken(const std::string& token);
    
    /**
     * @brief 检查 Token 是否过期
     * 
     * @param token JWT Token字符串
     * @return bool 是否过期
     */
    static bool isTokenExpired(const std::string& token);
    
    /**
     * @brief 从 Token 中提取用户ID
     * 
     * @param token JWT Token字符串
     * @return int 用户ID
     */
    static int getUserIdFromToken(const std::string& token);
    
    /**
     * @brief 从 Token 中提取用户名
     * 
     * @param token JWT Token字符串
     * @return std::string 用户名
     */
    static std::string getUsernameFromToken(const std::string& token);

private:
    /**
     * @brief Base64URL 编码
     */
    static std::string base64UrlEncode(const std::string& input);
    
    /**
     * @brief Base64URL 解码
     */
    static std::string base64UrlDecode(const std::string& input);
    
    /**
     * @brief 计算 HMAC-SHA256 签名
     */
    static std::string hmacSha256(const std::string& data, const std::string& key);
    
    /**
     * @brief 获取当前时间戳（秒）
     */
    static int64_t getCurrentTimestamp();
};

} // namespace utils
} // namespace auth_module
