#include "JwtMiddleware.h"
#include "ApiResponse.h"
#include <drogon/drogon.h>
#include <trantor/utils/Logger.h>
#include <json/json.h>

using namespace auth;

JwtMiddleware::JwtMiddleware()
{
    std::string jwtSecret = "your-super-secret-key-change-in-production-min-256-bits";
    std::string jwtIssuer = "drogon-auth";
    
    auto& config = app().getCustomConfig();
    if (!config.isNull())
    {
        jwtSecret = config.get("jwt_secret", jwtSecret).asString();
        jwtIssuer = config.get("jwt_issuer", jwtIssuer).asString();
    }
    
    _jwtUtils = std::make_shared<JwtUtils>(jwtSecret, jwtIssuer);
}

void JwtMiddleware::invoke(const HttpRequestPtr& req,
                            MiddlewareNextCallback&& nextCb,
                            MiddlewareCallback&& mcb)
{
    std::string path = req->path();
    LOG_INFO << "JwtMiddleware invoked for path: " << path;
    
    if (isAuthPath(path))
    {
        LOG_INFO << "Auth path, skipping middleware";
        nextCb(std::move(mcb));
        return;
    }
    
    std::string token = extractToken(req);
    LOG_INFO << "Extracted token: " << (token.empty() ? "empty" : "present");
    
    if (token.empty())
    {
        mcb(createUnauthorizedResponse("Authorization token required"));
        return;
    }
    
    auto payload = _jwtUtils->verifyToken(token);
    if (!payload.has_value())
    {
        LOG_INFO << "Token verification failed";
        mcb(createUnauthorizedResponse("Invalid or expired token"));
        return;
    }
    
    LOG_INFO << "Token verified, user_id: " << payload->userId;
    req->getAttributes()->insert("user_id", std::optional<int>(payload->userId));
    req->getAttributes()->insert("username", payload->username);
    req->getAttributes()->insert("email", payload->email);
    req->getAttributes()->insert("jwt_payload", *payload);
    
    nextCb(std::move(mcb));
}

bool JwtMiddleware::isAuthPath(const std::string& path) const
{
    if (path == "/api/auth/register" || path == "/api/auth/login")
    {
        return true;
    }
    return false;
}

std::string JwtMiddleware::extractToken(const HttpRequestPtr& req) const
{
    std::string authHeader = req->getHeader("Authorization");
    
    if (!authHeader.empty())
    {
        const std::string prefix = "Bearer ";
        if (authHeader.substr(0, prefix.length()) == prefix)
        {
            return authHeader.substr(prefix.length());
        }
    }
    
    std::string tokenParam = req->getParameter("token");
    if (!tokenParam.empty())
    {
        return tokenParam;
    }
    
    return "";
}

HttpResponsePtr JwtMiddleware::createUnauthorizedResponse(const std::string& message) const
{
    return ApiResponse::unauthorized(message);
}
