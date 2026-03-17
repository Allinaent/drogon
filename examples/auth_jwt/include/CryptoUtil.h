#pragma once
#include <string>

class CryptoUtil
{
  public:
    static std::string hashPassword(const std::string &password);
    static bool verifyPassword(const std::string &password, const std::string &hash);

  private:
    static constexpr int BCRYPT_ROUNDS = 12;
    static std::string generateSalt();
    static std::string bcryptHash(const std::string &password, const std::string &salt);
};
