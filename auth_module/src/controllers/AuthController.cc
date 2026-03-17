#include "AuthController.h"
#include "PasswordUtils.h"
#include "ApiResponse.h"
#include <drogon/drogon.h>
#include <trantor/utils/Logger.h>
#include <chrono>

using namespace auth;

AuthController::AuthController()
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

orm::DbClientPtr AuthController::getDbClient()
{
    return app().getDbClient();
}

void AuthController::userRegister(const HttpRequestPtr& req,
                                   std::function<void(const HttpResponsePtr&)>&& callback)
{
    auto json = req->getJsonObject();
    if (!json)
    {
        callback(ApiResponse::error(400, "Invalid JSON format"));
        return;
    }
    
    std::string errorMsg;
    if (!validateRegisterInput(*json, errorMsg))
    {
        callback(ApiResponse::error(400, errorMsg));
        return;
    }
    
    std::string username = (*json)["username"].asString();
    std::string password = (*json)["password"].asString();
    std::string email = (*json)["email"].asString();
    
    if (isUsernameExists(username))
    {
        callback(ApiResponse::error(409, "Username already exists", k409Conflict));
        return;
    }
    
    if (isEmailExists(email))
    {
        callback(ApiResponse::error(409, "Email already exists", k409Conflict));
        return;
    }
    
    std::string hashedPassword = PasswordUtils::hashPassword(password);
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
    
    getDbClient()->execSqlAsync(
        "INSERT INTO users (username, password, email, created_at, updated_at) VALUES (?, ?, ?, ?, ?) RETURNING id",
        [this, callback, username, email, timestamp](const orm::Result& result) {
            if (result.empty())
            {
                callback(ApiResponse::serverError("Failed to create user"));
                return;
            }
            
            int userId = result[0]["id"].as<int>();
            
            Json::Value data;
            data["id"] = userId;
            data["username"] = username;
            data["email"] = email;
            data["created_at"] = timestamp;
            
            callback(ApiResponse::created(data, "User registered successfully"));
        },
        [callback](const orm::DrogonDbException& e) {
            LOG_ERROR << "Database error: " << e.base().what();
            callback(ApiResponse::serverError("Database error"));
        },
        username, hashedPassword, email, timestamp, timestamp
    );
}

void AuthController::userLogin(const HttpRequestPtr& req,
                                std::function<void(const HttpResponsePtr&)>&& callback)
{
    auto json = req->getJsonObject();
    if (!json)
    {
        callback(ApiResponse::error(400, "Invalid JSON format"));
        return;
    }
    
    std::string errorMsg;
    if (!validateLoginInput(*json, errorMsg))
    {
        callback(ApiResponse::error(400, errorMsg));
        return;
    }
    
    std::string username = (*json)["username"].asString();
    std::string password = (*json)["password"].asString();
    
    getDbClient()->execSqlAsync(
        "SELECT id, username, password, email FROM users WHERE username = ?",
        [this, callback, password](const orm::Result& result) {
            if (result.empty())
            {
                callback(ApiResponse::error(401, "Invalid username or password", k401Unauthorized));
                return;
            }
            
            auto row = result[0];
            int userId = row["id"].as<int>();
            std::string dbUsername = row["username"].as<std::string>();
            std::string dbPassword = row["password"].as<std::string>();
            std::string dbEmail = row["email"].as<std::string>();
            
            if (!PasswordUtils::verifyPassword(password, dbPassword))
            {
                callback(ApiResponse::error(401, "Invalid username or password", k401Unauthorized));
                return;
            }
            
            JwtPayload payload;
            payload.userId = userId;
            payload.username = dbUsername;
            payload.email = dbEmail;
            payload.issuedAt = std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::system_clock::now().time_since_epoch()).count();
            payload.expiresAt = payload.issuedAt + JwtUtils::TOKEN_EXPIRATION_SECONDS;
            
            std::string token = _jwtUtils->generateToken(payload);
            
            Json::Value data;
            data["token"] = token;
            data["expires_in"] = JwtUtils::TOKEN_EXPIRATION_SECONDS;
            data["user"]["id"] = userId;
            data["user"]["username"] = dbUsername;
            data["user"]["email"] = dbEmail;
            
            callback(ApiResponse::success(data, "Login successful"));
        },
        [callback](const orm::DrogonDbException& e) {
            LOG_ERROR << "Database error: " << e.base().what();
            callback(ApiResponse::serverError("Database error"));
        },
        username
    );
}

void AuthController::getUserInfo(const HttpRequestPtr& req,
                                  std::function<void(const HttpResponsePtr&)>&& callback)
{
    auto userIdAttr = req->getAttributes()->get<std::optional<int>>("user_id");
    if (!userIdAttr.has_value())
    {
        callback(ApiResponse::unauthorized());
        return;
    }
    
    int userId = userIdAttr.value();
    
    getDbClient()->execSqlAsync(
        "SELECT id, username, email, created_at FROM users WHERE id = ?",
        [callback](const orm::Result& result) {
            if (result.empty())
            {
                callback(ApiResponse::error(404, "User not found", k404NotFound));
                return;
            }
            
            auto row = result[0];
            Json::Value data;
            data["id"] = row["id"].as<int>();
            data["username"] = row["username"].as<std::string>();
            data["email"] = row["email"].as<std::string>();
            data["created_at"] = row["created_at"].as<int64_t>();
            
            callback(ApiResponse::success(data));
        },
        [callback](const orm::DrogonDbException& e) {
            LOG_ERROR << "Database error: " << e.base().what();
            callback(ApiResponse::serverError("Database error"));
        },
        userId
    );
}

bool AuthController::validateRegisterInput(const Json::Value& json, std::string& errorMsg)
{
    if (!json.isMember("username") || json["username"].asString().empty())
    {
        errorMsg = "Username is required";
        return false;
    }
    
    if (!json.isMember("password") || json["password"].asString().empty())
    {
        errorMsg = "Password is required";
        return false;
    }
    
    if (!json.isMember("email") || json["email"].asString().empty())
    {
        errorMsg = "Email is required";
        return false;
    }
    
    std::string username = json["username"].asString();
    if (username.length() < 3 || username.length() > 50)
    {
        errorMsg = "Username must be between 3 and 50 characters";
        return false;
    }
    
    std::string password = json["password"].asString();
    if (password.length() < 6)
    {
        errorMsg = "Password must be at least 6 characters";
        return false;
    }
    
    std::string email = json["email"].asString();
    if (email.find('@') == std::string::npos)
    {
        errorMsg = "Invalid email format";
        return false;
    }
    
    return true;
}

bool AuthController::validateLoginInput(const Json::Value& json, std::string& errorMsg)
{
    if (!json.isMember("username") || json["username"].asString().empty())
    {
        errorMsg = "Username is required";
        return false;
    }
    
    if (!json.isMember("password") || json["password"].asString().empty())
    {
        errorMsg = "Password is required";
        return false;
    }
    
    return true;
}

bool AuthController::isUsernameExists(const std::string& username)
{
    auto result = getDbClient()->execSqlSync(
        "SELECT COUNT(*) as count FROM users WHERE username = ?",
        username
    );
    
    if (!result.empty() && result[0]["count"].as<int>() > 0)
    {
        return true;
    }
    return false;
}

bool AuthController::isEmailExists(const std::string& email)
{
    auto result = getDbClient()->execSqlSync(
        "SELECT COUNT(*) as count FROM users WHERE email = ?",
        email
    );
    
    if (!result.empty() && result[0]["count"].as<int>() > 0)
    {
        return true;
    }
    return false;
}
