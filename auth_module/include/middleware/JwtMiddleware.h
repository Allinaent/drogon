#pragma once

#include <drogon/HttpMiddleware.h>
#include <string>

using namespace drogon;

namespace auth_module {
namespace middleware {

/**
 * @brief JWT 验证中间件
 * 
 * 拦截除 /api/auth/* 外的所有请求
 * 验证请求头中的 JWT Token 有效性
 * 将用户信息注入请求属性以便后续使用
 */
class JwtMiddleware : public drogon::HttpMiddleware<JwtMiddleware> {
public:
    JwtMiddleware();
    ~JwtMiddleware() = default;
    
    /**
     * @brief 中间件名称
     */
    static constexpr const char* PROJECT_NAME = "JwtMiddleware";
    
    /**
     * @brief 执行中间件逻辑
     * 
     * @param req HTTP请求对象
     * @param callback 回调函数
     */
    void invoke(const HttpRequestPtr& req, 
                MiddlewareNextCallback&& nextCb, 
                MiddlewareCallback&& callback) override;
    
    /**
     * @brief 设置 JWT 密钥
     * 
     * @param secret 密钥字符串
     */
    void setJwtSecret(const std::string& secret);

private:
    std::string _jwtSecret;
    
    /**
     * @brief 从请求头中提取 Token
     * 
     * @param req HTTP请求对象
     * @return std::string Token字符串
     */
    std::string extractToken(const HttpRequestPtr& req);
    
    /**
     * @brief 检查路径是否需要跳过验证
     * 
     * @param path 请求路径
     * @return bool 是否需要跳过
     */
    bool shouldSkipAuth(const std::string& path);
    
    /**
     * @brief 创建未授权响应
     * 
     * @param message 错误消息
     * @return HttpResponsePtr 响应对象
     */
    HttpResponsePtr createUnauthorizedResponse(const std::string& message);
    
    /**
     * @brief 从配置加载 JWT 密钥
     */
    void loadJwtSecret();
};

} // namespace middleware
} // namespace auth_module
