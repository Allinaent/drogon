#include "middleware/JwtMiddleware.h"
#include "utils/JwtUtil.h"
#include "utils/ResponseUtil.h"
#include <drogon/drogon.h>

// 外部全局变量声明（定义在 main.cc）
extern std::string g_jwtSecret;

namespace auth_module {
namespace middleware {

JwtMiddleware::JwtMiddleware() {
    // 构造函数中不做任何可能触发事件循环的操作
}

void JwtMiddleware::invoke(const HttpRequestPtr& req, 
                           MiddlewareNextCallback&& nextCb, 
                           MiddlewareCallback&& callback) {
    std::string path = req->getPath();
    
    // 检查是否需要跳过验证
    if (shouldSkipAuth(path)) {
        nextCb([callback](const HttpResponsePtr& resp) {
            callback(resp);
        });
        return;
    }
    
    // 提取 Token
    std::string token = extractToken(req);
    if (token.empty()) {
        LOG_WARN << "No token provided for path: " << path;
        callback(createUnauthorizedResponse("Authorization token is required"));
        return;
    }
    
    // 验证 Token
    if (!utils::JwtUtil::verifyToken(token, g_jwtSecret)) {
        if (utils::JwtUtil::isTokenExpired(token)) {
            LOG_WARN << "Token expired for path: " << path;
            callback(utils::ResponseUtil::error(
                utils::ResponseUtil::HTTP_UNAUTHORIZED,
                utils::ResponseUtil::CODE_TOKEN_EXPIRED,
                "Token has expired"
            ));
            return;
        }
        
        LOG_WARN << "Invalid token for path: " << path;
        callback(createUnauthorizedResponse("Invalid token"));
        return;
    }
    
    // 解析 Token 获取用户信息
    int userId = utils::JwtUtil::getUserIdFromToken(token);
    std::string username = utils::JwtUtil::getUsernameFromToken(token);
    
    if (userId == 0) {
        LOG_ERROR << "Failed to extract user ID from token";
        callback(createUnauthorizedResponse("Invalid token format"));
        return;
    }
    
    // 将用户信息注入请求属性
    req->attributes()->insert("userId", userId);
    req->attributes()->insert("username", username);
    req->attributes()->insert("token", token);
    
    LOG_DEBUG << "Token validated for user: " << username << " (ID: " << userId << ")";
    
    // 继续处理请求
    nextCb([callback](const HttpResponsePtr& resp) {
        callback(resp);
    });
}

std::string JwtMiddleware::extractToken(const HttpRequestPtr& req) {
    // 从 Authorization 头中提取
    std::string authHeader = req->getHeader("Authorization");
    
    if (authHeader.empty()) {
        return "";
    }
    
    // 检查 Bearer 前缀
    const std::string bearerPrefix = "Bearer ";
    if (authHeader.length() > bearerPrefix.length() && 
        authHeader.substr(0, bearerPrefix.length()) == bearerPrefix) {
        return authHeader.substr(bearerPrefix.length());
    }
    
    // 如果没有 Bearer 前缀，直接返回整个值
    return authHeader;
}

bool JwtMiddleware::shouldSkipAuth(const std::string& path) {
    // 跳过 /api/auth/* 路径
    if (path.find("/api/auth/") == 0) {
        return true;
    }
    
    // 跳过健康检查端点
    if (path == "/health" || path == "/ping") {
        return true;
    }
    
    // 跳过静态资源
    if (path.find("/static/") == 0 || 
        path.find("/assets/") == 0 ||
        path == "/favicon.ico") {
        return true;
    }
    
    return false;
}

HttpResponsePtr JwtMiddleware::createUnauthorizedResponse(const std::string& message) {
    return utils::ResponseUtil::unauthorized(message);
}

} // namespace middleware
} // namespace auth_module
