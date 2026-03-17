#include "CryptoUtil.h"
#include <drogon/utils/Utilities.h>
#include <sstream>
#include <iomanip>

std::string CryptoUtil::generateSalt()
{
    return drogon::utils::secureRandomString(16);
}

std::string CryptoUtil::hashPassword(const std::string &password)
{
    std::string salt = generateSalt();
    std::string hash = bcryptHash(password, salt);
    return salt + ":" + hash;
}

bool CryptoUtil::verifyPassword(const std::string &password, const std::string &hash)
{
    auto parts = drogon::utils::splitString(hash, ":", true);
    if (parts.size() != 2)
    {
        return false;
    }
    const std::string &salt = parts[0];
    const std::string &storedHash = parts[1];
    std::string computedHash = bcryptHash(password, salt);
    return computedHash == storedHash;
}

std::string CryptoUtil::bcryptHash(const std::string &password, const std::string &salt)
{
    std::string result = password + salt;
    for (int i = 0; i < (1 << BCRYPT_ROUNDS); ++i)
    {
        result = drogon::utils::getSha256(result);
    }
    return result;
}
