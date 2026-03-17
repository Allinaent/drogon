#pragma once

#include <drogon/HttpController.h>
#include <string>

using namespace drogon;

namespace auth_module {
namespace controllers {

/**
 * @brief 认证控制器
 * 
 * 处理用户注册、登录等认证相关请求
 * 路径前缀: /api/auth
 */
class AuthController : public drogon::HttpController<AuthController> {
public:
    METHOD_LIST_BEGIN
    
    // 用户注册接口: POST /api/auth/register
    ADD_METHOD_TO(AuthController::userRegister, "/api/auth/register", 
                  Post, Options);
    
    // 用户登录接口: POST /api/auth/login
    ADD_METHOD_TO(AuthController::userLogin, "/api/auth/login", 
                  Post, Options);
    
    // 获取当前用户信息: GET /api/auth/me
    // 注意：JWT 验证在控制器内部处理
    ADD_METHOD_TO(AuthController::getCurrentUser, "/api/auth/me", 
                  Get, Options);
    
    METHOD_LIST_END
    
    AuthController();
    ~AuthController() = default;
    
    /**
     * @brief 用户注册
     * 
     * 接收 JSON: {"username": "xxx", "password": "xxx", "email": "xxx"}
     * 返回用户信息（不含密码）
     */
    void userRegister(const HttpRequestPtr& req, 
                      std::function<void(const HttpResponsePtr&)>&& callback);
    
    /**
     * @brief 用户登录
     * 
     * 接收 JSON: {"username": "xxx", "password": "xxx"}
     * 验证成功后返回 JWT token
     */
    void userLogin(const HttpRequestPtr& req, 
                   std::function<void(const HttpResponsePtr&)>&& callback);
    
    /**
     * @brief 获取当前登录用户信息
     * 
     * 需要 JWT Token 验证
     */
    void getCurrentUser(const HttpRequestPtr& req, 
                        std::function<void(const HttpResponsePtr&)>&& callback);

private:
    std::string _jwtSecret;
    
    /**
     * @brief 从配置中加载 JWT 密钥
     */
    void loadJwtSecret();
    
    /**
     * @brief 验证注册请求参数
     */
    bool validateRegisterParams(const Json::Value& body, std::string& errorMsg);
    
    /**
     * @brief 验证登录请求参数
     */
    bool validateLoginParams(const Json::Value& body, std::string& errorMsg);
    
    /**
     * @brief 从请求头中提取 Token
     */
    std::string extractToken(const HttpRequestPtr& req);
};

} // namespace controllers
} // namespace auth_module
