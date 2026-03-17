#pragma once

#include <string>

namespace auth_module {
namespace utils {

/**
 * @brief Bcrypt 密码加密工具类
 *
 * 提供密码的哈希加密和验证功能
 * 使用 bcrypt 算法，自动处理盐值
 */
class BcryptUtil {
public:
    // 默认工作因子（cost factor）
    static constexpr int DEFAULT_WORK_FACTOR = 12;

    /**
     * @brief 对密码进行 bcrypt 哈希加密
     *
     * @param password 明文密码
     * @param workFactor 工作因子（4-31），默认12
     * @return std::string 哈希后的密码
     */
    static std::string hashPassword(const std::string& password, int workFactor = DEFAULT_WORK_FACTOR);

    /**
     * @brief 验证密码是否匹配
     *
     * @param password 明文密码
     * @param hash 哈希后的密码
     * @return bool 验证结果
     */
    static bool verifyPassword(const std::string& password, const std::string& hash);

private:
    /**
     * @brief Base64 编码
     */
    static std::string base64Encode(const unsigned char* data, size_t length);

    /**
     * @brief Base64 解码
     */
    static std::string base64Decode(const std::string& encoded);

    /**
     * @brief PBKDF2 风格的迭代哈希
     *
     * 使用 SHA256 进行多次迭代哈希
     */
    static std::string pbkdf2Hash(const std::string& password, const std::string& salt, int iterations);
};

} // namespace utils
} // namespace auth_module
