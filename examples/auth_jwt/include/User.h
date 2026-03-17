#pragma once
#include <drogon/orm/Result.h>
#include <drogon/orm/Row.h>
#include <drogon/orm/Field.h>
#include <drogon/orm/SqlBinder.h>
#include <drogon/orm/Mapper.h>
#include <drogon/orm/BaseBuilder.h>
#ifdef __cpp_impl_coroutine
#include <drogon/orm/CoroMapper.h>
#endif
#include <trantor/utils/Date.h>
#include <json/json.h>
#include <string>
#include <vector>
#include <tuple>

namespace drogon
{
namespace orm
{
class DbClient;
using DbClientPtr = std::shared_ptr<DbClient>;
}
}

namespace model
{

class User
{
  public:
    struct Cols
    {
        static const std::string _id;
        static const std::string _username;
        static const std::string _passwordHash;
        static const std::string _email;
        static const std::string _createdAt;
    };

    static const std::string tableName;
    static const bool hasPrimaryKey;
    static const std::string primaryKeyName;
    static const int primaryKeyNumber;
    using PrimaryKeyType = int64_t;
    const PrimaryKeyType &getPrimaryKey() const noexcept;

    User() = default;
    explicit User(const drogon::orm::Row &r, const ssize_t indexOffset = 0) noexcept;
    explicit User(const Json::Value &pJson) noexcept(false);

    const int64_t &getId() const noexcept;
    const std::string &getUsername() const noexcept;
    const std::string &getPasswordHash() const noexcept;
    const std::string &getEmail() const noexcept;
    const trantor::Date &getCreatedAt() const noexcept;

    void setId(const int64_t &id) noexcept;
    void setUsername(const std::string &username) noexcept;
    void setPasswordHash(const std::string &passwordHash) noexcept;
    void setEmail(const std::string &email) noexcept;
    void setCreatedAt(const trantor::Date &createdAt) noexcept;

    Json::Value toJson() const;

    static const std::string &sqlForFindingByPrimaryKey()
    {
        static const std::string sql = "select * from " + tableName + " where id = ?";
        return sql;
    }

    static const std::string &sqlForDeletingByPrimaryKey()
    {
        static const std::string sql = "delete from " + tableName + " where id = ?";
        return sql;
    }

    std::string sqlForInserting(bool &needSelection) const
    {
        std::string sql = "insert into " + tableName + " (";
        size_t parametersCount = 0;
        needSelection = true;
        if (_dirtyFlags[1])
        {
            sql += "username,";
            ++parametersCount;
        }
        if (_dirtyFlags[2])
        {
            sql += "password_hash,";
            ++parametersCount;
        }
        if (_dirtyFlags[3])
        {
            sql += "email,";
            ++parametersCount;
        }
        if (_dirtyFlags[4])
        {
            sql += "created_at,";
            ++parametersCount;
        }
        if (parametersCount > 0)
        {
            sql[sql.length() - 1] = ')';
            sql += " values (";
        }
        else
            sql += ") values (";
        if (_dirtyFlags[1])
            sql.append("?,");
        if (_dirtyFlags[2])
            sql.append("?,");
        if (_dirtyFlags[3])
            sql.append("?,");
        if (_dirtyFlags[4])
            sql.append("?,");
        sql[sql.length() - 1] = ')';
        return sql;
    }

  private:
    friend drogon::orm::Mapper<User>;
    friend drogon::orm::BaseBuilder<User, true, true>;
    friend drogon::orm::BaseBuilder<User, true, false>;
    friend drogon::orm::BaseBuilder<User, false, true>;
    friend drogon::orm::BaseBuilder<User, false, false>;
#ifdef __cpp_impl_coroutine
    friend drogon::orm::CoroMapper<User>;
#endif

    static const std::vector<std::string> &insertColumns() noexcept;
    void outputArgs(drogon::orm::internal::SqlBinder &binder) const;
    const std::vector<std::string> updateColumns() const;
    void updateArgs(drogon::orm::internal::SqlBinder &binder) const;
    void updateId(const uint64_t id);

    int64_t _id = 0;
    std::string _username;
    std::string _passwordHash;
    std::string _email;
    trantor::Date _createdAt;
    bool _dirtyFlags[5] = {false};
};

}
