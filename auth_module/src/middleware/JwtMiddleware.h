#pragma once

#include <drogon/HttpMiddleware.h>
#include <memory>
#include "JwtUtils.h"

using namespace drogon;

namespace auth
{

class JwtMiddleware : public HttpMiddleware<JwtMiddleware, true>
{
public:
    JwtMiddleware();
    
    void invoke(const HttpRequestPtr& req,
                MiddlewareNextCallback&& nextCb,
                MiddlewareCallback&& mcb) override;
    
private:
    JwtUtilsPtr _jwtUtils;
    
    bool isAuthPath(const std::string& path) const;
    std::string extractToken(const HttpRequestPtr& req) const;
    HttpResponsePtr createUnauthorizedResponse(const std::string& message) const;
};

}
