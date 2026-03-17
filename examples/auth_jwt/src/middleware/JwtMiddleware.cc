#include "JwtMiddleware.h"
#include <drogon/HttpRequest.h>
#include <json/json.h>
#include <string_view>
#include <algorithm>

void JwtFilter::doFilter(const HttpRequestPtr &req,
                         FilterCallback &&fcb,
                         FilterChainCallback &&fccb)
{
    auto path = req->getPath();
    
    if (isPublicPath(path))
    {
        fccb();
        return;
    }

    std::string token = extractToken(req);
    
    if (token.empty())
    {
        fcb(createErrorResponse(401, "Missing authorization token", k401Unauthorized));
        return;
    }

    if (!JwtUtil::validateToken(token))
    {
        fcb(createErrorResponse(401, "Invalid or expired token", k401Unauthorized));
        return;
    }

    Json::Value payload = JwtUtil::getPayload(token);
    req->attributes()->insert("user_payload", std::make_shared<Json::Value>(payload));

    fccb();
}

bool JwtFilter::isPublicPath(const std::string &path) const
{
    if (path.size() >= 10 && path.compare(0, 10, "/api/auth/") == 0)
    {
        return true;
    }
    
    if (path == "/api/auth/register" || path == "/api/auth/login")
    {
        return true;
    }

    std::string_view pathView(path);
    if (pathView.starts_with("/api/auth/"))
    {
        return true;
    }

    return false;
}

std::string JwtFilter::extractToken(const HttpRequestPtr &req) const
{
    std::string authHeader = req->getHeader("Authorization");
    
    if (authHeader.empty())
    {
        return "";
    }

    size_t bearerPos = authHeader.find("Bearer ");
    if (bearerPos != 0)
    {
        return "";
    }

    return authHeader.substr(7);
}

HttpResponsePtr JwtFilter::createErrorResponse(int code, const std::string &message, HttpStatusCode status) const
{
    Json::Value json;
    json["code"] = code;
    json["message"] = message;
    auto resp = HttpResponse::newHttpJsonResponse(json);
    resp->setStatusCode(status);
    return resp;
}
