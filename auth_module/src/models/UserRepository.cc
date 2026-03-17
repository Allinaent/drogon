#include "models/UserRepository.h"
#include <drogon/drogon.h>

namespace auth_module {
namespace models {

UserRepository::UserRepository(drogon::orm::DbClientPtr dbClient)
    : _dbClient(dbClient) {
    if (!_dbClient) {
        LOG_ERROR << "Database client is null";
    }
}

std::optional<User> UserRepository::findById(int id) {
    if (!_dbClient) {
        return std::nullopt;
    }
    
    try {
        auto result = _dbClient->execSqlSync(
            "SELECT id, username, password, email, created_at, updated_at "
            "FROM users WHERE id = $1",
            id
        );
        
        if (result.size() > 0) {
            return User::fromDbRow(result[0]);
        }
    } catch (const std::exception& e) {
        LOG_ERROR << "Error finding user by ID: " << e.what();
    }
    
    return std::nullopt;
}

std::optional<User> UserRepository::findByUsername(const std::string& username) {
    if (!_dbClient) {
        return std::nullopt;
    }
    
    try {
        auto result = _dbClient->execSqlSync(
            "SELECT id, username, password, email, created_at, updated_at "
            "FROM users WHERE username = $1",
            username
        );
        
        if (result.size() > 0) {
            return User::fromDbRow(result[0]);
        }
    } catch (const std::exception& e) {
        LOG_ERROR << "Error finding user by username: " << e.what();
    }
    
    return std::nullopt;
}

std::optional<User> UserRepository::findByEmail(const std::string& email) {
    if (!_dbClient) {
        return std::nullopt;
    }
    
    try {
        auto result = _dbClient->execSqlSync(
            "SELECT id, username, password, email, created_at, updated_at "
            "FROM users WHERE email = $1",
            email
        );
        
        if (result.size() > 0) {
            return User::fromDbRow(result[0]);
        }
    } catch (const std::exception& e) {
        LOG_ERROR << "Error finding user by email: " << e.what();
    }
    
    return std::nullopt;
}

bool UserRepository::existsByUsername(const std::string& username) {
    if (!_dbClient) {
        return false;
    }
    
    try {
        auto result = _dbClient->execSqlSync(
            "SELECT COUNT(*) FROM users WHERE username = $1",
            username
        );
        
        if (result.size() > 0) {
            return result[0][0].as<int>() > 0;
        }
    } catch (const std::exception& e) {
        LOG_ERROR << "Error checking username existence: " << e.what();
    }
    
    return false;
}

bool UserRepository::existsByEmail(const std::string& email) {
    if (!_dbClient) {
        return false;
    }
    
    try {
        auto result = _dbClient->execSqlSync(
            "SELECT COUNT(*) FROM users WHERE email = $1",
            email
        );
        
        if (result.size() > 0) {
            return result[0][0].as<int>() > 0;
        }
    } catch (const std::exception& e) {
        LOG_ERROR << "Error checking email existence: " << e.what();
    }
    
    return false;
}

int UserRepository::create(const User& user) {
    if (!_dbClient) {
        return 0;
    }
    
    try {
        auto result = _dbClient->execSqlSync(
            "INSERT INTO users (username, password, email, created_at, updated_at) "
            "VALUES ($1, $2, $3, datetime('now'), datetime('now'))",
            user.getUsername(),
            user.getPassword(),
            user.getEmail()
        );
        
        // 获取最后插入的ID
        auto idResult = _dbClient->execSqlSync("SELECT last_insert_rowid()");
        if (idResult.size() > 0) {
            return idResult[0][0].as<int>();
        }
    } catch (const std::exception& e) {
        LOG_ERROR << "Error creating user: " << e.what();
    }
    
    return 0;
}

bool UserRepository::update(const User& user) {
    if (!_dbClient) {
        return false;
    }
    
    try {
        auto result = _dbClient->execSqlSync(
            "UPDATE users SET username = $1, password = $2, email = $3, updated_at = datetime('now') "
            "WHERE id = $4",
            user.getUsername(),
            user.getPassword(),
            user.getEmail(),
            user.getId()
        );
        
        return result.affectedRows() > 0;
    } catch (const std::exception& e) {
        LOG_ERROR << "Error updating user: " << e.what();
    }
    
    return false;
}

bool UserRepository::remove(int id) {
    if (!_dbClient) {
        return false;
    }
    
    try {
        auto result = _dbClient->execSqlSync(
            "DELETE FROM users WHERE id = $1",
            id
        );
        
        return result.affectedRows() > 0;
    } catch (const std::exception& e) {
        LOG_ERROR << "Error deleting user: " << e.what();
    }
    
    return false;
}

void UserRepository::createTableIfNotExists() {
    if (!_dbClient) {
        return;
    }
    
    try {
        // SQLite3 语法
        _dbClient->execSqlSync(
            "CREATE TABLE IF NOT EXISTS users ("
            "    id INTEGER PRIMARY KEY AUTOINCREMENT,"
            "    username VARCHAR(50) UNIQUE NOT NULL,"
            "    password VARCHAR(255) NOT NULL,"
            "    email VARCHAR(100) UNIQUE NOT NULL,"
            "    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,"
            "    updated_at DATETIME DEFAULT CURRENT_TIMESTAMP"
            ")"
        );
        
        LOG_INFO << "Users table created or already exists";
    } catch (const std::exception& e) {
        LOG_ERROR << "Error creating users table: " << e.what();
    }
}

} // namespace models
} // namespace auth_module
