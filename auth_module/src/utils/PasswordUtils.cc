#include "PasswordUtils.h"
#include <drogon/utils/Utilities.h>
#include <openssl/rand.h>
#include <openssl/evp.h>
#include <sstream>
#include <iomanip>
#include <stdexcept>

namespace
{

std::string simpleHash(const std::string& password, const std::string& salt, int iterations)
{
    unsigned char hash[32];
    
    PKCS5_PBKDF2_HMAC(
        password.c_str(),
        static_cast<int>(password.length()),
        reinterpret_cast<const unsigned char*>(salt.c_str()),
        static_cast<int>(salt.length()),
        iterations,
        EVP_sha256(),
        32,
        hash
    );
    
    std::ostringstream oss;
    for (int i = 0; i < 32; ++i)
    {
        oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
    }
    
    return oss.str();
}

}

namespace auth
{

std::string PasswordUtils::hashPassword(const std::string& password)
{
    std::string salt = generateSalt();
    std::string hash = simpleHash(password, salt, (1 << BCRYPT_WORK_FACTOR));
    
    std::ostringstream oss;
    oss << "$pbkdf2$" << BCRYPT_WORK_FACTOR << "$" << salt << "$" << hash;
    
    return oss.str();
}

bool PasswordUtils::verifyPassword(const std::string& password, const std::string& hash)
{
    if (hash.substr(0, 8) != "$pbkdf2$")
    {
        return false;
    }
    
    size_t firstDollar = hash.find('$', 8);
    if (firstDollar == std::string::npos)
    {
        return false;
    }
    
    int workFactor = std::stoi(hash.substr(8, firstDollar - 8));
    
    size_t secondDollar = hash.find('$', firstDollar + 1);
    if (secondDollar == std::string::npos)
    {
        return false;
    }
    
    std::string salt = hash.substr(firstDollar + 1, secondDollar - firstDollar - 1);
    std::string storedHash = hash.substr(secondDollar + 1);
    
    std::string computedHash = simpleHash(password, salt, (1 << workFactor));
    
    return computedHash == storedHash;
}

std::string PasswordUtils::generateSalt()
{
    unsigned char buffer[16];
    if (RAND_bytes(buffer, sizeof(buffer)) != 1)
    {
        throw std::runtime_error("Failed to generate random salt");
    }
    
    std::ostringstream oss;
    for (int i = 0; i < 16; ++i)
    {
        oss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(buffer[i]);
    }
    
    return oss.str();
}

}
