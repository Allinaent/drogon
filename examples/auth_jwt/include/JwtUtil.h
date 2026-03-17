#pragma once
#include <drogon/utils/Utilities.h>
#include <json/json.h>
#include <string>
#include <chrono>

class JwtUtil
{
  public:
    static std::string createToken(const std::string &username, int64_t userId);
    static bool validateToken(const std::string &token);
    static Json::Value getPayload(const std::string &token);

    static constexpr int TOKEN_EXPIRY_HOURS = 24;

  private:
    static std::string base64UrlEncode(const std::string &input);
    static std::string base64UrlDecode(const std::string &input);
    static std::string hmacSha256(const std::string &data, const std::string &key);
    static const std::string JWT_SECRET;
};
