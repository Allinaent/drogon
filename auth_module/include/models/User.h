#pragma once

#include <string>
#include <chrono>
#include <json/json.h>
#include <drogon/orm/Row.h>

namespace auth_module {
namespace models {

/**
 * @brief 用户模型类
 * 
 * 表示系统用户实体，包含用户基本信息
 */
class User {
public:
    User();
    ~User() = default;
    
    // Getters
    int getId() const { return _id; }
    const std::string& getUsername() const { return _username; }
    const std::string& getPassword() const { return _password; }
    const std::string& getEmail() const { return _email; }
    const std::chrono::system_clock::time_point& getCreatedAt() const { return _createdAt; }
    const std::chrono::system_clock::time_point& getUpdatedAt() const { return _updatedAt; }
    
    // Setters
    void setId(int id) { _id = id; }
    void setUsername(const std::string& username) { _username = username; }
    void setPassword(const std::string& password) { _password = password; }
    void setEmail(const std::string& email) { _email = email; }
    void setCreatedAt(const std::chrono::system_clock::time_point& createdAt) { _createdAt = createdAt; }
    void setUpdatedAt(const std::chrono::system_clock::time_point& updatedAt) { _updatedAt = updatedAt; }
    
    /**
     * @brief 转换为 JSON 对象（不包含密码）
     * 
     * @return Json::Value JSON对象
     */
    Json::Value toJson() const;
    
    /**
     * @brief 从 JSON 对象创建用户
     * 
     * @param json JSON对象
     * @return User 用户对象
     */
    static User fromJson(const Json::Value& json);
    
    /**
     * @brief 从数据库行创建用户
     * 
     * @param row 数据库行
     * @return User 用户对象
     */
    static User fromDbRow(const drogon::orm::Row& row);

private:
    int _id;                                    // 用户ID
    std::string _username;                      // 用户名
    std::string _password;                      // 密码（哈希值）
    std::string _email;                         // 邮箱
    std::chrono::system_clock::time_point _createdAt;  // 创建时间
    std::chrono::system_clock::time_point _updatedAt;  // 更新时间
};

} // namespace models
} // namespace auth_module
