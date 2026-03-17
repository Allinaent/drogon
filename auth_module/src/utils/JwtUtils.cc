#include "JwtUtils.h"
#include <drogon/utils/Utilities.h>
#include <openssl/hmac.h>
#include <openssl/sha.h>
#include <openssl/evp.h>
#include <sstream>
#include <iomanip>
#include <chrono>

using namespace auth;

JwtUtils::JwtUtils(const std::string& secret, const std::string& issuer)
    : _secret(secret), _issuer(issuer)
{
}

std::string JwtUtils::generateToken(const JwtPayload& payload) const
{
    Json::Value header;
    header["alg"] = "HS256";
    header["typ"] = "JWT";
    
    Json::Value payloadJson;
    payloadJson["sub"] = payload.userId;
    payloadJson["username"] = payload.username;
    payloadJson["email"] = payload.email;
    payloadJson["iat"] = payload.issuedAt;
    payloadJson["exp"] = payload.expiresAt;
    payloadJson["iss"] = _issuer;
    
    Json::StreamWriterBuilder writer;
    writer["indentation"] = "";
    std::string headerStr = Json::writeString(writer, header);
    std::string payloadStr = Json::writeString(writer, payloadJson);
    
    std::string encodedHeader = base64UrlEncode(
        reinterpret_cast<const unsigned char*>(headerStr.c_str()),
        headerStr.length()
    );
    std::string encodedPayload = base64UrlEncode(
        reinterpret_cast<const unsigned char*>(payloadStr.c_str()),
        payloadStr.length()
    );
    
    std::string signature = createSignature(encodedHeader, encodedPayload);
    
    return encodedHeader + "." + encodedPayload + "." + signature;
}

std::optional<JwtPayload> JwtUtils::verifyToken(const std::string& token) const
{
    size_t firstDot = token.find('.');
    size_t secondDot = token.find('.', firstDot + 1);
    
    if (firstDot == std::string::npos || secondDot == std::string::npos)
    {
        return std::nullopt;
    }
    
    std::string encodedHeader = token.substr(0, firstDot);
    std::string encodedPayload = token.substr(firstDot + 1, secondDot - firstDot - 1);
    std::string signature = token.substr(secondDot + 1);
    
    std::string expectedSignature = createSignature(encodedHeader, encodedPayload);
    if (signature != expectedSignature)
    {
        return std::nullopt;
    }
    
    std::string payloadStr = base64UrlDecode(encodedPayload);
    
    Json::CharReaderBuilder reader;
    Json::Value payloadJson;
    std::istringstream stream(payloadStr);
    std::string errors;
    
    if (!Json::parseFromStream(reader, stream, &payloadJson, &errors))
    {
        return std::nullopt;
    }
    
    int64_t now = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()
    ).count();
    
    if (payloadJson.isMember("exp"))
    {
        int64_t exp = payloadJson["exp"].asInt64();
        if (now > exp)
        {
            return std::nullopt;
        }
    }
    
    JwtPayload payload;
    payload.userId = payloadJson["sub"].asInt();
    payload.username = payloadJson["username"].asString();
    payload.email = payloadJson["email"].asString();
    payload.issuedAt = payloadJson["iat"].asInt64();
    payload.expiresAt = payloadJson["exp"].asInt64();
    
    return payload;
}

std::string JwtUtils::base64Encode(const unsigned char* data, size_t len)
{
    return drogon::utils::base64Encode(data, len, false, true);
}

std::string JwtUtils::base64Decode(const std::string& encoded)
{
    return drogon::utils::base64Decode(encoded);
}

std::string JwtUtils::base64UrlEncode(const unsigned char* data, size_t len)
{
    std::string encoded = drogon::utils::base64Encode(data, len, true, false);
    
    for (char& c : encoded)
    {
        if (c == '+') c = '-';
        else if (c == '/') c = '_';
    }
    
    return encoded;
}

std::string JwtUtils::base64UrlDecode(const std::string& encoded)
{
    std::string modified = encoded;
    
    for (char& c : modified)
    {
        if (c == '-') c = '+';
        else if (c == '_') c = '/';
    }
    
    while (modified.length() % 4 != 0)
    {
        modified += '=';
    }
    
    return drogon::utils::base64Decode(modified);
}

std::string JwtUtils::createSignature(const std::string& header, const std::string& payload) const
{
    std::string data = header + "." + payload;
    std::string signature = hmacSha256(data, _secret);
    return base64UrlEncode(
        reinterpret_cast<const unsigned char*>(signature.c_str()),
        signature.length()
    );
}

std::string JwtUtils::hmacSha256(const std::string& data, const std::string& key) const
{
    unsigned char result[EVP_MAX_MD_SIZE];
    unsigned int resultLen = 0;
    
    HMAC(EVP_sha256(),
         key.c_str(), static_cast<int>(key.length()),
         reinterpret_cast<const unsigned char*>(data.c_str()), data.length(),
         result, &resultLen);
    
    return std::string(reinterpret_cast<char*>(result), resultLen);
}
