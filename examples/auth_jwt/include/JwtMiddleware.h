#pragma once
#include <drogon/HttpFilter.h>
#include <drogon/HttpResponse.h>
#include <string>
#include "JwtUtil.h"

using namespace drogon;

class JwtFilter : public drogon::HttpFilter<JwtFilter, false>
{
  public:
    JwtMiddleware() = default;

    void doFilter(const HttpRequestPtr &req,
                  FilterCallback &&fcb,
                  FilterChainCallback &&fccb) override;

  private:
    bool isPublicPath(const std::string &path) const;
    std::string extractToken(const HttpRequestPtr &req) const;
    HttpResponsePtr createErrorResponse(int code, const std::string &message, HttpStatusCode status) const;
};
