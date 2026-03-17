#include "User.h"

using namespace drogon::orm;
using namespace trantor;

namespace model
{

const std::string User::Cols::_id = "id";
const std::string User::Cols::_username = "username";
const std::string User::Cols::_passwordHash = "password_hash";
const std::string User::Cols::_email = "email";
const std::string User::Cols::_createdAt = "created_at";

const std::string User::tableName = "users";
const bool User::hasPrimaryKey = true;
const std::string User::primaryKeyName = "id";
const int User::primaryKeyNumber = 1;

const User::PrimaryKeyType &User::getPrimaryKey() const noexcept
{
    return _id;
}

User::User(const Row &r, const ssize_t indexOffset) noexcept
{
    size_t offset = static_cast<size_t>(indexOffset);
    _id = r[offset + 0].as<int64_t>();
    _username = r[offset + 1].as<std::string>();
    _passwordHash = r[offset + 2].as<std::string>();
    _email = r[offset + 3].as<std::string>();
    auto timeStr = r[offset + 4].as<std::string>();
    _createdAt = Date::fromDbString(timeStr);
}

User::User(const Json::Value &pJson) noexcept(false)
{
    if (pJson.isMember("id"))
        _id = pJson["id"].asInt64();
    if (pJson.isMember("username"))
        _username = pJson["username"].asString();
    if (pJson.isMember("password_hash"))
        _passwordHash = pJson["password_hash"].asString();
    if (pJson.isMember("email"))
        _email = pJson["email"].asString();
    if (pJson.isMember("created_at"))
        _createdAt = Date::fromDbString(pJson["created_at"].asString());
}

const int64_t &User::getId() const noexcept
{
    return _id;
}

const std::string &User::getUsername() const noexcept
{
    return _username;
}

const std::string &User::getPasswordHash() const noexcept
{
    return _passwordHash;
}

const std::string &User::getEmail() const noexcept
{
    return _email;
}

const Date &User::getCreatedAt() const noexcept
{
    return _createdAt;
}

void User::setId(const int64_t &id) noexcept
{
    _id = id;
    _dirtyFlags[0] = true;
}

void User::setUsername(const std::string &username) noexcept
{
    _username = username;
    _dirtyFlags[1] = true;
}

void User::setPasswordHash(const std::string &passwordHash) noexcept
{
    _passwordHash = passwordHash;
    _dirtyFlags[2] = true;
}

void User::setEmail(const std::string &email) noexcept
{
    _email = email;
    _dirtyFlags[3] = true;
}

void User::setCreatedAt(const Date &createdAt) noexcept
{
    _createdAt = createdAt;
    _dirtyFlags[4] = true;
}

const std::vector<std::string> &User::insertColumns() noexcept
{
    static const std::vector<std::string> cols{
        "username",
        "password_hash",
        "email",
        "created_at"};
    return cols;
}

void User::outputArgs(internal::SqlBinder &binder) const
{
    binder << _username << _passwordHash << _email << _createdAt;
}

const std::vector<std::string> User::updateColumns() const
{
    std::vector<std::string> cols;
    if (_dirtyFlags[1]) cols.push_back("username");
    if (_dirtyFlags[2]) cols.push_back("password_hash");
    if (_dirtyFlags[3]) cols.push_back("email");
    if (_dirtyFlags[4]) cols.push_back("created_at");
    return cols;
}

void User::updateArgs(internal::SqlBinder &binder) const
{
    if (_dirtyFlags[1]) binder << _username;
    if (_dirtyFlags[2]) binder << _passwordHash;
    if (_dirtyFlags[3]) binder << _email;
    if (_dirtyFlags[4]) binder << _createdAt;
}

void User::updateId(const uint64_t id)
{
    _id = static_cast<int64_t>(id);
}

Json::Value User::toJson() const
{
    Json::Value json;
    json["id"] = static_cast<Json::Int64>(_id);
    json["username"] = _username;
    json["email"] = _email;
    json["created_at"] = _createdAt.toDbString();
    return json;
}

}
