#include "models/User.h"
#include <drogon/orm/Row.h>
#include <drogon/orm/Field.h>
#include <drogon/drogon.h>
#include <json/json.h>

namespace auth_module {
namespace models {

User::User()
    : _id(0),
      _username(""),
      _password(""),
      _email(""),
      _createdAt(std::chrono::system_clock::now()),
      _updatedAt(std::chrono::system_clock::now()) {
}

Json::Value User::toJson() const {
    Json::Value json;
    json["id"] = _id;
    json["username"] = _username;
    json["email"] = _email;
    
    // 转换时间戳为 ISO 8601 格式
    auto timeToString = [](const std::chrono::system_clock::time_point& tp) -> std::string {
        auto time = std::chrono::system_clock::to_time_t(tp);
        std::tm tm = *std::gmtime(&time);
        char buf[30];
        std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &tm);
        return std::string(buf);
    };
    
    json["createdAt"] = timeToString(_createdAt);
    json["updatedAt"] = timeToString(_updatedAt);
    
    return json;
}

User User::fromJson(const Json::Value& json) {
    User user;
    
    if (json.isMember("id") && json["id"].isInt()) {
        user._id = json["id"].asInt();
    }
    
    if (json.isMember("username") && json["username"].isString()) {
        user._username = json["username"].asString();
    }
    
    if (json.isMember("password") && json["password"].isString()) {
        user._password = json["password"].asString();
    }
    
    if (json.isMember("email") && json["email"].isString()) {
        user._email = json["email"].asString();
    }
    
    return user;
}

User User::fromDbRow(const drogon::orm::Row& row) {
    User user;
    
    try {
        if (!row["id"].isNull()) {
            user._id = row["id"].as<int>();
        }
        
        if (!row["username"].isNull()) {
            user._username = row["username"].as<std::string>();
        }
        
        if (!row["password"].isNull()) {
            user._password = row["password"].as<std::string>();
        }
        
        if (!row["email"].isNull()) {
            user._email = row["email"].as<std::string>();
        }
        
        if (!row["created_at"].isNull()) {
            // 从数据库时间戳转换为 time_point
            // 这里简化处理，实际应根据数据库类型进行转换
            user._createdAt = std::chrono::system_clock::now();
        }
        
        if (!row["updated_at"].isNull()) {
            user._updatedAt = std::chrono::system_clock::now();
        }
    } catch (const std::exception& e) {
        LOG_ERROR << "Error parsing user from DB row: " << e.what();
    }
    
    return user;
}

} // namespace models
} // namespace auth_module
