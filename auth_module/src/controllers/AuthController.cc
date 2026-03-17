#include "controllers/AuthController.h"
#include "utils/JwtUtil.h"
#include "utils/BcryptUtil.h"
#include "utils/ResponseUtil.h"
#include <drogon/drogon.h>
#include <json/json.h>
#include <sqlite3.h>

// 外部全局变量声明（定义在 main.cc）
extern std::string g_jwtSecret;
extern std::string g_dbFilename;

namespace auth_module {
namespace controllers {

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
static std::shared_ptr<SimpleDb> g_db;
static std::mutex g_dbMutex;

// 获取数据库实例 - 延迟初始化
std::shared_ptr<SimpleDb> getDb() {
    std::lock_guard<std::mutex> lock(g_dbMutex);
    if (!g_db) {
        g_db = std::make_shared<SimpleDb>(g_dbFilename);
        // 创建表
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

AuthController::AuthController() {
    // 构造函数中不做任何可能触发事件循环的操作
}

void AuthController::loadJwtSecret() {
    if (!_jwtSecret.empty()) {
        return; // 已经加载过
    }
    _jwtSecret = g_jwtSecret;
}

std::string AuthController::extractToken(const HttpRequestPtr& req) {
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

void AuthController::userRegister(const HttpRequestPtr& req, 
                                  std::function<void(const HttpResponsePtr&)>&& callback) {
    // 处理 OPTIONS 预检请求
    if (req->getMethod() == drogon::Options) {
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->addHeader("Access-Control-Allow-Origin", "*");
        resp->addHeader("Access-Control-Allow-Methods", "POST, OPTIONS");
        resp->addHeader("Access-Control-Allow-Headers", "Content-Type");
        callback(resp);
        return;
    }
    
    auto body = req->getJsonObject();
    if (!body) {
        callback(utils::ResponseUtil::badRequest("Invalid JSON body"));
        return;
    }
    
    std::string errorMsg;
    if (!validateRegisterParams(*body, errorMsg)) {
        callback(utils::ResponseUtil::badRequest(errorMsg));
        return;
    }
    
    std::string username = (*body)["username"].asString();
    std::string password = (*body)["password"].asString();
    std::string email = (*body)["email"].asString();
    
    auto db = getDb();
    if (!db || !db->isValid()) {
        callback(utils::ResponseUtil::internalError("Database not available"));
        return;
    }
    
    // 检查用户名是否已存在
    auto existing = db->query("SELECT COUNT(*) as count FROM users WHERE username = ?", {username});
    if (!existing.empty() && !existing[0]["count"].empty() && std::stoi(existing[0]["count"]) > 0) {
        callback(utils::ResponseUtil::error(
            utils::ResponseUtil::HTTP_BAD_REQUEST,
            utils::ResponseUtil::CODE_USER_EXISTS,
            "Username already exists"
        ));
        return;
    }
    
    // 检查邮箱是否已存在
    existing = db->query("SELECT COUNT(*) as count FROM users WHERE email = ?", {email});
    if (!existing.empty() && !existing[0]["count"].empty() && std::stoi(existing[0]["count"]) > 0) {
        callback(utils::ResponseUtil::error(
            utils::ResponseUtil::HTTP_BAD_REQUEST,
            utils::ResponseUtil::CODE_USER_EXISTS,
            "Email already exists"
        ));
        return;
    }
    
    // 加密密码
    std::string hashedPassword = utils::BcryptUtil::hashPassword(password);
    
    // 创建用户
    if (!db->execute("INSERT INTO users (username, password, email) VALUES (?, ?, ?)", 
                     {username, hashedPassword, email})) {
        callback(utils::ResponseUtil::internalError("Failed to create user"));
        return;
    }
    
    int userId = db->lastInsertId();
    
    Json::Value userJson;
    userJson["id"] = userId;
    userJson["username"] = username;
    userJson["email"] = email;
    
    LOG_INFO << "User registered successfully: " << username;
    callback(utils::ResponseUtil::success(userJson, "User registered successfully"));
}

void AuthController::userLogin(const HttpRequestPtr& req, 
                               std::function<void(const HttpResponsePtr&)>&& callback) {
    if (req->getMethod() == drogon::Options) {
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->addHeader("Access-Control-Allow-Origin", "*");
        resp->addHeader("Access-Control-Allow-Methods", "POST, OPTIONS");
        resp->addHeader("Access-Control-Allow-Headers", "Content-Type");
        callback(resp);
        return;
    }
    
    auto body = req->getJsonObject();
    if (!body) {
        callback(utils::ResponseUtil::badRequest("Invalid JSON body"));
        return;
    }
    
    std::string errorMsg;
    if (!validateLoginParams(*body, errorMsg)) {
        callback(utils::ResponseUtil::badRequest(errorMsg));
        return;
    }
    
    std::string username = (*body)["username"].asString();
    std::string password = (*body)["password"].asString();
    
    auto db = getDb();
    if (!db || !db->isValid()) {
        callback(utils::ResponseUtil::internalError("Database not available"));
        return;
    }
    
    // 查找用户
    auto users = db->query("SELECT id, username, password, email FROM users WHERE username = ?", {username});
    if (users.empty()) {
        callback(utils::ResponseUtil::error(
            utils::ResponseUtil::HTTP_UNAUTHORIZED,
            utils::ResponseUtil::CODE_USER_NOT_FOUND,
            "Invalid username or password"
        ));
        return;
    }
    
    std::string storedHash = users[0]["password"];
    
    // 验证密码
    if (!utils::BcryptUtil::verifyPassword(password, storedHash)) {
        callback(utils::ResponseUtil::error(
            utils::ResponseUtil::HTTP_UNAUTHORIZED,
            utils::ResponseUtil::CODE_INVALID_PASSWORD,
            "Invalid username or password"
        ));
        return;
    }
    
    // 加载 JWT 密钥
    loadJwtSecret();
    
    int userId = std::stoi(users[0]["id"]);
    std::string userEmail = users[0]["email"];
    
    // 生成 JWT Token
    std::string token = utils::JwtUtil::generateToken(userId, username, _jwtSecret);
    
    Json::Value userJson;
    userJson["id"] = userId;
    userJson["username"] = username;
    userJson["email"] = userEmail;
    
    Json::Value data;
    data["token"] = token;
    data["tokenType"] = "Bearer";
    data["expiresIn"] = utils::JwtUtil::MAX_TOKEN_AGE;
    data["user"] = userJson;
    
    LOG_INFO << "User logged in successfully: " << username;
    callback(utils::ResponseUtil::success(data, "Login successful"));
}

void AuthController::getCurrentUser(const HttpRequestPtr& req, 
                                    std::function<void(const HttpResponsePtr&)>&& callback) {
    if (req->getMethod() == drogon::Options) {
        auto resp = drogon::HttpResponse::newHttpResponse();
        resp->addHeader("Access-Control-Allow-Origin", "*");
        resp->addHeader("Access-Control-Allow-Methods", "GET, OPTIONS");
        resp->addHeader("Access-Control-Allow-Headers", "Content-Type, Authorization");
        callback(resp);
        return;
    }
    
    // 加载 JWT 密钥
    loadJwtSecret();
    
    // 提取并验证 Token
    std::string token = extractToken(req);
    if (token.empty()) {
        callback(utils::ResponseUtil::unauthorized("Authorization token is required"));
        return;
    }
    
    // 验证 Token
    if (!utils::JwtUtil::verifyToken(token, _jwtSecret)) {
        if (utils::JwtUtil::isTokenExpired(token)) {
            callback(utils::ResponseUtil::error(
                utils::ResponseUtil::HTTP_UNAUTHORIZED,
                utils::ResponseUtil::CODE_TOKEN_EXPIRED,
                "Token has expired"
            ));
            return;
        }
        callback(utils::ResponseUtil::unauthorized("Invalid token"));
        return;
    }
    
    // 从 Token 中提取用户ID
    int userId = utils::JwtUtil::getUserIdFromToken(token);
    if (userId == 0) {
        callback(utils::ResponseUtil::unauthorized("Invalid token format"));
        return;
    }
    
    auto db = getDb();
    if (!db || !db->isValid()) {
        callback(utils::ResponseUtil::internalError("Database not available"));
        return;
    }
    
    auto users = db->query("SELECT id, username, email FROM users WHERE id = ?", {std::to_string(userId)});
    if (users.empty()) {
        callback(utils::ResponseUtil::error(
            utils::ResponseUtil::HTTP_NOT_FOUND,
            utils::ResponseUtil::CODE_USER_NOT_FOUND,
            "User not found"
        ));
        return;
    }
    
    Json::Value userJson;
    userJson["id"] = std::stoi(users[0]["id"]);
    userJson["username"] = users[0]["username"];
    userJson["email"] = users[0]["email"];
    
    callback(utils::ResponseUtil::success(userJson));
}

bool AuthController::validateRegisterParams(const Json::Value& body, std::string& errorMsg) {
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

bool AuthController::validateLoginParams(const Json::Value& body, std::string& errorMsg) {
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

} // namespace controllers
} // namespace auth_module
