#pragma once
#include <drogon/HttpSimpleController.h>
#include <drogon/HttpAppFramework.h>
#include <drogon/orm/Mapper.h>
#include <json/json.h>
#include <string>
#include "User.h"
#include "JwtUtil.h"
#include "CryptoUtil.h"

using namespace drogon;

class AuthController : public drogon::HttpSimpleController<AuthController>
{
  public:
    void asyncHandleHttpRequest(
        const HttpRequestPtr &req,
        std::function<void(const HttpResponsePtr &)> &&callback) override;

    PATH_LIST_BEGIN
    PATH_ADD("/api/auth/register", Post, Options);
    PATH_ADD("/api/auth/login", Post, Options);
    PATH_LIST_END

  private:
    void handleRegister(const HttpRequestPtr &req,
                        std::function<void(const HttpResponsePtr &)> &&callback);
    void handleLogin(const HttpRequestPtr &req,
                     std::function<void(const HttpResponsePtr &)> &&callback);
    
    HttpResponsePtr createErrorResponse(int code, const std::string &message, HttpStatusCode status);
    HttpResponsePtr createJsonResponse(const Json::Value &data, HttpStatusCode status = k200OK);
    
    drogon::orm::DbClientPtr getDbClient() const
    {
        return app().getDbClient();
    }
};
