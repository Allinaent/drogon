#include "AuthController.h"
#include <drogon/HttpResponse.h>
#include <drogon/HttpAppFramework.h>
#include <drogon/orm/Mapper.h>
#include <trantor/utils/Date.h>
#include <trantor/utils/Logger.h>
#include <regex>

void AuthController::asyncHandleHttpRequest(
    const HttpRequestPtr &req,
    std::function<void(const HttpResponsePtr &)> &&callback)
{
    auto path = req->getPath();
    if (path == "/api/auth/register")
    {
        handleRegister(req, std::move(callback));
    }
    else if (path == "/api/auth/login")
    {
        handleLogin(req, std::move(callback));
    }
    else
    {
        callback(createErrorResponse(404, "Not Found", k404NotFound));
    }
}

void AuthController::handleRegister(
    const HttpRequestPtr &req,
    std::function<void(const HttpResponsePtr &)> &&callback)
{
    auto json = req->getJsonObject();
    if (!json)
    {
        callback(createErrorResponse(400, "Invalid JSON request", k400BadRequest));
        return;
    }

    if (!json->isMember("username") || !json->isMember("password") || !json->isMember("email"))
    {
        callback(createErrorResponse(400, "Missing required fields: username, password, email", k400BadRequest));
        return;
    }

    std::string username = (*json)["username"].asString();
    std::string password = (*json)["password"].asString();
    std::string email = (*json)["email"].asString();

    if (username.empty() || password.empty() || email.empty())
    {
        callback(createErrorResponse(400, "Fields cannot be empty", k400BadRequest));
        return;
    }

    std::regex emailRegex(R"([a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,})");
    if (!std::regex_match(email, emailRegex))
    {
        callback(createErrorResponse(400, "Invalid email format", k400BadRequest));
        return;
    }

    auto dbClient = getDbClient();
    drogon::orm::Mapper<model::User> mapper(dbClient);

    mapper.findBy(drogon::orm::Criteria(model::User::Cols::_username, drogon::orm::CompareOperator::EQ, username),
        [this, callback, password, email, username, mapper](std::vector<model::User> existingUsers) mutable
        {
            if (!existingUsers.empty())
            {
                callback(createErrorResponse(400, "Username already exists", k400BadRequest));
                return;
            }
            
            std::string passwordHash = CryptoUtil::hashPassword(password);
            
            model::User user;
            user.setUsername(username);
            user.setPasswordHash(passwordHash);
            user.setEmail(email);
            user.setCreatedAt(trantor::Date::now());

            mapper.insert(user,
                [this, callback](model::User newUser)
                {
                    callback(createJsonResponse(newUser.toJson()));
                },
                [this, callback](const drogon::orm::DrogonDbException &e)
                {
                    LOG_ERROR << "Database error: " << e.base().what();
                    callback(createErrorResponse(500, "Database error", k500InternalServerError));
                });
        },
        [this, callback](const drogon::orm::DrogonDbException &e)
        {
            LOG_ERROR << "Database error: " << e.base().what();
            callback(createErrorResponse(500, "Database error", k500InternalServerError));
        });
}

void AuthController::handleLogin(
    const HttpRequestPtr &req,
    std::function<void(const HttpResponsePtr &)> &&callback)
{
    auto json = req->getJsonObject();
    if (!json)
    {
        callback(createErrorResponse(400, "Invalid JSON request", k400BadRequest));
        return;
    }

    if (!json->isMember("username") || !json->isMember("password"))
    {
        callback(createErrorResponse(400, "Missing required fields: username, password", k400BadRequest));
        return;
    }

    std::string username = (*json)["username"].asString();
    std::string password = (*json)["password"].asString();

    if (username.empty() || password.empty())
    {
        callback(createErrorResponse(400, "Fields cannot be empty", k400BadRequest));
        return;
    }

    auto dbClient = getDbClient();
    drogon::orm::Mapper<model::User> mapper(dbClient);

    mapper.findBy(drogon::orm::Criteria(model::User::Cols::_username, drogon::orm::CompareOperator::EQ, username),
        [this, callback, password](std::vector<model::User> users)
        {
            if (users.empty())
            {
                callback(createErrorResponse(401, "Invalid username or password", k401Unauthorized));
                return;
            }

            const auto &user = users[0];
            if (!CryptoUtil::verifyPassword(password, user.getPasswordHash()))
            {
                callback(createErrorResponse(401, "Invalid username or password", k401Unauthorized));
                return;
            }

            std::string token = JwtUtil::createToken(user.getUsername(), user.getId());
            
            Json::Value result;
            result["token"] = token;
            result["token_type"] = "Bearer";
            result["expires_in"] = JwtUtil::TOKEN_EXPIRY_HOURS * 3600;
            
            callback(createJsonResponse(result));
        },
        [this, callback](const drogon::orm::DrogonDbException &e)
        {
            LOG_ERROR << "Database error: " << e.base().what();
            callback(createErrorResponse(500, "Database error", k500InternalServerError));
        });
}

HttpResponsePtr AuthController::createErrorResponse(int code, const std::string &message, HttpStatusCode status)
{
    Json::Value json;
    json["code"] = code;
    json["message"] = message;
    auto resp = HttpResponse::newHttpJsonResponse(json);
    resp->setStatusCode(status);
    return resp;
}

HttpResponsePtr AuthController::createJsonResponse(const Json::Value &data, HttpStatusCode status)
{
    Json::Value json;
    json["code"] = 200;
    json["data"] = data;
    auto resp = HttpResponse::newHttpJsonResponse(json);
    resp->setStatusCode(status);
    return resp;
}
