#pragma once

#include <string>

namespace auth
{

class PasswordUtils
{
public:
    static constexpr int BCRYPT_WORK_FACTOR = 12;
    
    static std::string hashPassword(const std::string& password);
    static bool verifyPassword(const std::string& password, const std::string& hash);
    static std::string generateSalt();
};

}
