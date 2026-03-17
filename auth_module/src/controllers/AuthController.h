#pragma once

#include <drogon/HttpController.h>
#include <drogon/orm/DbClient.h>
#include <memory>
#include "JwtUtils.h"

using namespace drogon;

namespace auth
{

class AuthController : public HttpController<AuthController>
{
public:
    AuthController();
    
    void userRegister(const HttpRequestPtr& req,
                      std::function<void(const HttpResponsePtr&)>&& callback);
    
    void userLogin(const HttpRequestPtr& req,
                   std::function<void(const HttpResponsePtr&)>&& callback);
    
    void getUserInfo(const HttpRequestPtr& req,
                     std::function<void(const HttpResponsePtr&)>&& callback);
    
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(AuthController::userRegister, "/api/auth/register", Post);
    ADD_METHOD_TO(AuthController::userLogin, "/api/auth/login", Post);
    ADD_METHOD_TO(AuthController::getUserInfo, "/api/auth/user", Get, "auth::JwtMiddleware");
    METHOD_LIST_END
    
private:
    JwtUtilsPtr _jwtUtils;
    
    orm::DbClientPtr getDbClient();
    bool validateRegisterInput(const Json::Value& json, std::string& errorMsg);
    bool validateLoginInput(const Json::Value& json, std::string& errorMsg);
    bool isUsernameExists(const std::string& username);
    bool isEmailExists(const std::string& email);
};

}
