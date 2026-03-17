#include <drogon/drogon.h>
#include <iostream>
#include <fstream>
#include <json/json.h>
#include <sqlite3.h>
#include "utils/JwtUtil.h"
#include "utils/BcryptUtil.h"
#include "utils/ResponseUtil.h"

using namespace drogon;

// 全局配置
std::string g_jwtSecret = "your-secret-key-change-this-in-production";
std::string g_dbFilename = "auth_module.db";

// 简单的 SQLite 包装类
class SimpleDb {
public:
    SimpleDb(const std::string& filename) {
        int rc = sqlite3_open(filename.c_str(), &_db);
        if (rc != SQLITE_OK) {
            LOG_ERROR << "Cannot open database: " << sqlite3_errmsg(_db);
        }
    }
    
    ~SimpleDb() {
        if (_db) {
            sqlite3_close(_db);
        }
    }
    
    bool execute(const std::string& sql) {
        char* errMsg = nullptr;
        int rc = sqlite3_exec(_db, sql.c_str(), nullptr, nullptr, &errMsg);
        if (rc != SQLITE_OK) {
            LOG_ERROR << "SQL error: " << (errMsg ? errMsg : "unknown");
            if (errMsg) sqlite3_free(errMsg);
            return false;
        }
        return true;
    }
    
    bool execute(const std::string& sql, const std::vector<std::string>& params) {
        sqlite3_stmt* stmt;
        int rc = sqlite3_prepare_v2(_db, sql.c_str(), -1, &stmt, nullptr);
        if (rc != SQLITE_OK) {
            LOG_ERROR << "Prepare error: " << sqlite3_errmsg(_db);
            return false;
        }
        
        for (size_t i = 0; i < params.size(); ++i) {
            sqlite3_bind_text(stmt, i + 1, params[i].c_str(), -1, SQLITE_STATIC);
        }
        
        rc = sqlite3_step(stmt);
        sqlite3_finalize(stmt);
        
        return rc == SQLITE_DONE || rc == SQLITE_ROW;
    }
    
    std::vector<std::map<std::string, std::string>> query(const std::string& sql, const std::vector<std::string>& params) {
        std::vector<std::map<std::string, std::string>> results;
        sqlite3_stmt* stmt;
        
        int rc = sqlite3_prepare_v2(_db, sql.c_str(), -1, &stmt, nullptr);
        if (rc != SQLITE_OK) {
            LOG_ERROR << "Prepare error: " << sqlite3_errmsg(_db);
            return results;
        }
        
        for (size_t i = 0; i < params.size(); ++i) {
            sqlite3_bind_text(stmt, i + 1, params[i].c_str(), -1, SQLITE_STATIC);
        }
        
        int colCount = sqlite3_column_count(stmt);
        while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
            std::map<std::string, std::string> row;
            for (int i = 0; i < colCount; ++i) {
                const char* colName = sqlite3_column_name(stmt, i);
                const char* colValue = reinterpret_cast<const char*>(sqlite3_column_text(stmt, i));
                row[colName] = colValue ? colValue : "";
            }
            results.push_back(row);
        }
        
        sqlite3_finalize(stmt);
        return results;
    }
    
    int lastInsertId() {
        return static_cast<int>(sqlite3_last_insert_rowid(_db));
    }
    
    bool isValid() const { return _db != nullptr; }
    
private:
    sqlite3* _db = nullptr;
};

// 数据库实例
std::shared_ptr<SimpleDb> g_db;
std::mutex g_dbMutex;

std::shared_ptr<SimpleDb> getDb() {
    std::lock_guard<std::mutex> lock(g_dbMutex);
    if (!g_db) {
        g_db = std::make_shared<SimpleDb>(g_dbFilename);
        if (g_db->isValid()) {
            g_db->execute(
                "CREATE TABLE IF NOT EXISTS users ("
                "    id INTEGER PRIMARY KEY AUTOINCREMENT,"
                "    username VARCHAR(50) UNIQUE NOT NULL,"
                "    password VARCHAR(255) NOT NULL,"
                "    email VARCHAR(100) UNIQUE NOT NULL,"
                "    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,"
                "    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP"
                ")"
            );
        }
    }
    return g_db;
}

// 从请求头中提取 Token
std::string extractToken(const HttpRequestPtr& req) {
    std::string authHeader = req->getHeader("Authorization");
    if (authHeader.empty()) {
        return "";
    }
    
    const std::string bearerPrefix = "Bearer ";
    if (authHeader.length() > bearerPrefix.length() && 
        authHeader.substr(0, bearerPrefix.length()) == bearerPrefix) {
        return authHeader.substr(bearerPrefix.length());
    }
    return authHeader;
}

// 验证注册参数
bool validateRegisterParams(const Json::Value& body, std::string& errorMsg) {
    if (!body.isMember("username") || !body["username"].isString()) {
        errorMsg = "Username is required";
        return false;
    }
    
    std::string username = body["username"].asString();
    if (username.empty() || username.length() < 3 || username.length() > 50) {
        errorMsg = "Username must be between 3 and 50 characters";
        return false;
    }
    
    if (!body.isMember("password") || !body["password"].isString()) {
        errorMsg = "Password is required";
        return false;
    }
    
    std::string password = body["password"].asString();
    if (password.empty() || password.length() < 6) {
        errorMsg = "Password must be at least 6 characters";
        return false;
    }
    
    if (!body.isMember("email") || !body["email"].isString()) {
        errorMsg = "Email is required";
        return false;
    }
    
    std::string email = body["email"].asString();
    if (email.empty()) {
        errorMsg = "Email cannot be empty";
        return false;
    }
    
    if (email.find('@') == std::string::npos || email.find('.') == std::string::npos) {
        errorMsg = "Invalid email format";
        return false;
    }
    
    return true;
}

// 验证登录参数
bool validateLoginParams(const Json::Value& body, std::string& errorMsg) {
    if (!body.isMember("username") || !body["username"].isString()) {
        errorMsg = "Username is required";
        return false;
    }
    
    std::string username = body["username"].asString();
    if (username.empty()) {
        errorMsg = "Username cannot be empty";
        return false;
    }
    
    if (!body.isMember("password") || !body["password"].isString()) {
        errorMsg = "Password is required";
        return false;
    }
    
    std::string password = body["password"].asString();
    if (password.empty()) {
        errorMsg = "Password cannot be empty";
        return false;
    }
    
    return true;
}

// 从配置文件读取自定义配置
void loadCustomConfig(const std::string& configFile) {
    try {
        std::ifstream ifs(configFile);
        if (!ifs.is_open()) {
            LOG_WARN << "Cannot open config file: " << configFile;
            return;
        }
        
        Json::Value root;
        Json::CharReaderBuilder builder;
        std::string errors;
        
        if (!Json::parseFromStream(builder, ifs, &root, &errors)) {
            LOG_WARN << "Failed to parse config file: " << errors;
            return;
        }
        
        if (root.isMember("custom_config")) {
            auto customConfig = root["custom_config"];
            
            // 读取 JWT 密钥
            if (customConfig.isMember("jwt_secret")) {
                g_jwtSecret = customConfig["jwt_secret"].asString();
            }
            
            // 读取数据库文件名
            if (customConfig.isMember("db_filename")) {
                g_dbFilename = customConfig["db_filename"].asString();
            }
            
            // 配置日志级别
            if (customConfig.isMember("log_level")) {
                std::string logLevel = customConfig["log_level"].asString();
                if (logLevel == "DEBUG") {
                    trantor::Logger::setLogLevel(trantor::Logger::kDebug);
                } else if (logLevel == "INFO") {
                    trantor::Logger::setLogLevel(trantor::Logger::kInfo);
                } else if (logLevel == "WARN") {
                    trantor::Logger::setLogLevel(trantor::Logger::kWarn);
                } else if (logLevel == "ERROR") {
                    trantor::Logger::setLogLevel(trantor::Logger::kError);
                }
            }
        }
    } catch (const std::exception& e) {
        LOG_WARN << "Error loading custom config: " << e.what();
    }
}

// 定义控制器类
class AuthController : public drogon::HttpSimpleController<AuthController> {
public:
    virtual void asyncHandleHttpRequest(const HttpRequestPtr& req, 
                                        std::function<void(const HttpResponsePtr&)>&& callback) override {
        std::string path = req->getPath();
        
        if (path == "/api/auth/register" && req->getMethod() == Post) {
            handleRegister(req, std::move(callback));
        } else if (path == "/api/auth/login" && req->getMethod() == Post) {
            handleLogin(req, std::move(callback));
        } else if (path == "/api/auth/me" && req->getMethod() == Get) {
            handleGetCurrentUser(req, std::move(callback));
        } else {
            auto resp = HttpResponse::newHttpResponse();
            resp->setStatusCode(k404NotFound);
            callback(resp);
        }
    }
    
    PATH_LIST_BEGIN
    PATH_ADD("/api/auth/register", Post, Options);
    PATH_ADD("/api/auth/login", Post, Options);
    PATH_ADD("/api/auth/me", Get, Options);
    PATH_LIST_END
    
private:
    void handleRegister(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
        auto body = req->getJsonObject();
        if (!body) {
            callback(auth_module::utils::ResponseUtil::badRequest("Invalid JSON body"));
            return;
        }
        
        std::string errorMsg;
        if (!validateRegisterParams(*body, errorMsg)) {
            callback(auth_module::utils::ResponseUtil::badRequest(errorMsg));
            return;
        }
        
        std::string username = (*body)["username"].asString();
        std::string password = (*body)["password"].asString();
        std::string email = (*body)["email"].asString();
        
        auto db = getDb();
        if (!db || !db->isValid()) {
            callback(auth_module::utils::ResponseUtil::internalError("Database not available"));
            return;
        }
        
        // 检查用户名是否已存在
        auto existing = db->query("SELECT COUNT(*) as count FROM users WHERE username = ?", {username});
        if (!existing.empty() && !existing[0]["count"].empty() && std::stoi(existing[0]["count"]) > 0) {
            callback(auth_module::utils::ResponseUtil::error(
                auth_module::utils::ResponseUtil::HTTP_BAD_REQUEST,
                auth_module::utils::ResponseUtil::CODE_USER_EXISTS,
                "Username already exists"
            ));
            return;
        }
        
        // 检查邮箱是否已存在
        existing = db->query("SELECT COUNT(*) as count FROM users WHERE email = ?", {email});
        if (!existing.empty() && !existing[0]["count"].empty() && std::stoi(existing[0]["count"]) > 0) {
            callback(auth_module::utils::ResponseUtil::error(
                auth_module::utils::ResponseUtil::HTTP_BAD_REQUEST,
                auth_module::utils::ResponseUtil::CODE_USER_EXISTS,
                "Email already exists"
            ));
            return;
        }
        
        // 加密密码
        std::string hashedPassword = auth_module::utils::BcryptUtil::hashPassword(password);
        
        // 创建用户
        if (!db->execute("INSERT INTO users (username, password, email) VALUES (?, ?, ?)", 
                         {username, hashedPassword, email})) {
            callback(auth_module::utils::ResponseUtil::internalError("Failed to create user"));
            return;
        }
        
        int userId = db->lastInsertId();
        
        Json::Value userJson;
        userJson["id"] = userId;
        userJson["username"] = username;
        userJson["email"] = email;
        
        LOG_INFO << "User registered successfully: " << username;
        callback(auth_module::utils::ResponseUtil::success(userJson, "User registered successfully"));
    }
    
    void handleLogin(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
        auto body = req->getJsonObject();
        if (!body) {
            callback(auth_module::utils::ResponseUtil::badRequest("Invalid JSON body"));
            return;
        }
        
        std::string errorMsg;
        if (!validateLoginParams(*body, errorMsg)) {
            callback(auth_module::utils::ResponseUtil::badRequest(errorMsg));
            return;
        }
        
        std::string username = (*body)["username"].asString();
        std::string password = (*body)["password"].asString();
        
        auto db = getDb();
        if (!db || !db->isValid()) {
            callback(auth_module::utils::ResponseUtil::internalError("Database not available"));
            return;
        }
        
        // 查找用户
        auto users = db->query("SELECT id, username, password, email FROM users WHERE username = ?", {username});
        if (users.empty()) {
            callback(auth_module::utils::ResponseUtil::error(
                auth_module::utils::ResponseUtil::HTTP_UNAUTHORIZED,
                auth_module::utils::ResponseUtil::CODE_USER_NOT_FOUND,
                "Invalid username or password"
            ));
            return;
        }
        
        std::string storedHash = users[0]["password"];
        
        // 验证密码
        if (!auth_module::utils::BcryptUtil::verifyPassword(password, storedHash)) {
            callback(auth_module::utils::ResponseUtil::error(
                auth_module::utils::ResponseUtil::HTTP_UNAUTHORIZED,
                auth_module::utils::ResponseUtil::CODE_INVALID_PASSWORD,
                "Invalid username or password"
            ));
            return;
        }
        
        int userId = std::stoi(users[0]["id"]);
        std::string userEmail = users[0]["email"];
        
        // 生成 JWT Token
        std::string token = auth_module::utils::JwtUtil::generateToken(userId, username, g_jwtSecret);
        
        Json::Value userJson;
        userJson["id"] = userId;
        userJson["username"] = username;
        userJson["email"] = userEmail;
        
        Json::Value data;
        data["token"] = token;
        data["tokenType"] = "Bearer";
        data["expiresIn"] = auth_module::utils::JwtUtil::MAX_TOKEN_AGE;
        data["user"] = userJson;
        
        LOG_INFO << "User logged in successfully: " << username;
        callback(auth_module::utils::ResponseUtil::success(data, "Login successful"));
    }
    
    void handleGetCurrentUser(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
        // 提取并验证 Token
        std::string token = extractToken(req);
        if (token.empty()) {
            callback(auth_module::utils::ResponseUtil::unauthorized("Authorization token is required"));
            return;
        }
        
        // 验证 Token
        if (!auth_module::utils::JwtUtil::verifyToken(token, g_jwtSecret)) {
            if (auth_module::utils::JwtUtil::isTokenExpired(token)) {
                callback(auth_module::utils::ResponseUtil::error(
                    auth_module::utils::ResponseUtil::HTTP_UNAUTHORIZED,
                    auth_module::utils::ResponseUtil::CODE_TOKEN_EXPIRED,
                    "Token has expired"
                ));
                return;
            }
            callback(auth_module::utils::ResponseUtil::unauthorized("Invalid token"));
            return;
        }
        
        // 从 Token 中提取用户ID
        int userId = auth_module::utils::JwtUtil::getUserIdFromToken(token);
        if (userId == 0) {
            callback(auth_module::utils::ResponseUtil::unauthorized("Invalid token format"));
            return;
        }
        
        auto db = getDb();
        if (!db || !db->isValid()) {
            callback(auth_module::utils::ResponseUtil::internalError("Database not available"));
            return;
        }
        
        auto users = db->query("SELECT id, username, email FROM users WHERE id = ?", {std::to_string(userId)});
        if (users.empty()) {
            callback(auth_module::utils::ResponseUtil::error(
                auth_module::utils::ResponseUtil::HTTP_NOT_FOUND,
                auth_module::utils::ResponseUtil::CODE_USER_NOT_FOUND,
                "User not found"
            ));
            return;
        }
        
        Json::Value userJson;
        userJson["id"] = std::stoi(users[0]["id"]);
        userJson["username"] = users[0]["username"];
        userJson["email"] = users[0]["email"];
        
        callback(auth_module::utils::ResponseUtil::success(userJson));
    }
};

int main(int argc, char** argv) {
    // 加载配置文件
    std::string configFile = "config.json";
    if (argc > 1) {
        configFile = argv[1];
    }
    
    LOG_INFO << "Starting Auth Module Server...";
    LOG_INFO << "Config file: " << configFile;
    
    try {
        // 先加载自定义配置（在加载 Drogon 配置之前）
        loadCustomConfig(configFile);
        
        // 加载 Drogon 配置
        app().loadConfigFile(configFile);
        
        // 运行应用
        LOG_INFO << "Auth Module Server starting...";
        app().run();
    } catch (const std::exception& e) {
        LOG_ERROR << "Failed to start server: " << e.what();
        return 1;
    }
    
    return 0;
}
