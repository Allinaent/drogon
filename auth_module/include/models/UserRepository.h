#pragma once

#include "User.h"
#include <drogon/orm/DbClient.h>
#include <memory>
#include <optional>

namespace auth_module {
namespace models {

/**
 * @brief 用户数据访问对象
 * 
 * 提供用户数据的增删改查操作
 */
class UserRepository {
public:
    explicit UserRepository(drogon::orm::DbClientPtr dbClient);
    ~UserRepository() = default;
    
    /**
     * @brief 根据ID查找用户
     * 
     * @param id 用户ID
     * @return std::optional<User> 用户对象
     */
    std::optional<User> findById(int id);
    
    /**
     * @brief 根据用户名查找用户
     * 
     * @param username 用户名
     * @return std::optional<User> 用户对象
     */
    std::optional<User> findByUsername(const std::string& username);
    
    /**
     * @brief 根据邮箱查找用户
     * 
     * @param email 邮箱
     * @return std::optional<User> 用户对象
     */
    std::optional<User> findByEmail(const std::string& email);
    
    /**
     * @brief 检查用户名是否已存在
     * 
     * @param username 用户名
     * @return bool 是否存在
     */
    bool existsByUsername(const std::string& username);
    
    /**
     * @brief 检查邮箱是否已存在
     * 
     * @param email 邮箱
     * @return bool 是否存在
     */
    bool existsByEmail(const std::string& email);
    
    /**
     * @brief 创建新用户
     * 
     * @param user 用户对象
     * @return int 新用户ID
     */
    int create(const User& user);
    
    /**
     * @brief 更新用户信息
     * 
     * @param user 用户对象
     * @return bool 是否成功
     */
    bool update(const User& user);
    
    /**
     * @brief 删除用户
     * 
     * @param id 用户ID
     * @return bool 是否成功
     */
    bool remove(int id);
    
    /**
     * @brief 创建用户表
     * 
     * 如果不存在则创建
     */
    void createTableIfNotExists();

private:
    drogon::orm::DbClientPtr _dbClient;
};

} // namespace models
} // namespace auth_module
