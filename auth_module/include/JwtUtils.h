#pragma once

#include <string>
#include <memory>
#include <chrono>
#include <optional>
#include <json/json.h>

namespace auth
{

struct JwtPayload
{
    int userId;
    std::string username;
    std::string email;
    int64_t issuedAt;
    int64_t expiresAt;
};

class JwtUtils
{
public:
    static constexpr int64_t TOKEN_EXPIRATION_SECONDS = 86400;

    JwtUtils(const std::string& secret, const std::string& issuer = "drogon-auth");
    
    std::string generateToken(const JwtPayload& payload) const;
    std::optional<JwtPayload> verifyToken(const std::string& token) const;
    
    static std::string base64Encode(const unsigned char* data, size_t len);
    static std::string base64Decode(const std::string& encoded);
    static std::string base64UrlEncode(const unsigned char* data, size_t len);
    static std::string base64UrlDecode(const std::string& encoded);
    
private:
    std::string _secret;
    std::string _issuer;
    
    std::string createSignature(const std::string& header, const std::string& payload) const;
    std::string hmacSha256(const std::string& data, const std::string& key) const;
};

using JwtUtilsPtr = std::shared_ptr<JwtUtils>;

}
