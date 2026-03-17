#include "JwtUtil.h"
#include <drogon/HttpAppFramework.h>
#include <chrono>
#include <ctime>

const std::string JwtUtil::JWT_SECRET = drogon::app().getCustomConfig().get("jwt_secret", "your-256-bit-secret-key-here-keep-it-safe").asString();

std::string JwtUtil::base64UrlEncode(const std::string &input)
{
    auto output = drogon::utils::base64Encode(
        reinterpret_cast<const unsigned char *>(input.data()),
        input.size(),
        true,
        false);
    return output;
}

std::string JwtUtil::base64UrlDecode(const std::string &input)
{
    return drogon::utils::base64Decode(input);
}

std::string JwtUtil::hmacSha256(const std::string &data, const std::string &key)
{
    const size_t blockSize = 64;
    std::string keyPadded = key;
    if (keyPadded.size() > blockSize)
    {
        keyPadded = drogon::utils::getSha256(key);
    }
    keyPadded.resize(blockSize, 0);

    std::string oKeyPad, iKeyPad;
    oKeyPad.reserve(blockSize);
    iKeyPad.reserve(blockSize);
    for (size_t i = 0; i < blockSize; ++i)
    {
        oKeyPad.push_back(static_cast<char>(keyPadded[i] ^ 0x5c));
        iKeyPad.push_back(static_cast<char>(keyPadded[i] ^ 0x36));
    }

    std::string innerHash = drogon::utils::getSha256(iKeyPad + data);
    std::string outerHash = drogon::utils::getSha256(oKeyPad + innerHash);
    return outerHash;
}

std::string JwtUtil::createToken(const std::string &username, int64_t userId)
{
    Json::Value header;
    header["alg"] = "HS256";
    header["typ"] = "JWT";

    Json::StreamWriterBuilder builder;
    std::string headerStr = Json::writeString(builder, header);
    std::string encodedHeader = base64UrlEncode(headerStr);

    Json::Value payload;
    payload["sub"] = username;
    payload["user_id"] = static_cast<Json::Int64>(userId);
    payload["iat"] = static_cast<Json::Int64>(std::time(nullptr));
    payload["exp"] = static_cast<Json::Int64>(
        std::chrono::system_clock::to_time_t(
            std::chrono::system_clock::now() + std::chrono::hours(TOKEN_EXPIRY_HOURS)));

    std::string payloadStr = Json::writeString(builder, payload);
    std::string encodedPayload = base64UrlEncode(payloadStr);

    std::string signingInput = encodedHeader + "." + encodedPayload;
    std::string signature = hmacSha256(signingInput, JWT_SECRET);
    std::string encodedSignature = base64UrlEncode(signature);

    return encodedHeader + "." + encodedPayload + "." + encodedSignature;
}

bool JwtUtil::validateToken(const std::string &token)
{
    auto parts = drogon::utils::splitString(token, ".", true);
    if (parts.size() != 3)
    {
        return false;
    }

    const std::string &encodedHeader = parts[0];
    const std::string &encodedPayload = parts[1];
    const std::string &encodedSignature = parts[2];

    std::string signingInput = encodedHeader + "." + encodedPayload;
    std::string expectedSignature = hmacSha256(signingInput, JWT_SECRET);
    std::string expectedEncodedSig = base64UrlEncode(expectedSignature);

    if (encodedSignature != expectedEncodedSig)
    {
        return false;
    }

    try
    {
        Json::Reader reader;
        Json::Value payload;
        std::string payloadJson = base64UrlDecode(encodedPayload);
        if (reader.parse(payloadJson, payload))
        {
            if (payload.isMember("exp"))
            {
                auto expTime = payload["exp"].asInt64();
                if (expTime < std::time(nullptr))
                {
                    return false;
                }
            }
            return true;
        }
    }
    catch (...)
    {
    }
    return false;
}

Json::Value JwtUtil::getPayload(const std::string &token)
{
    Json::Value result;
    auto parts = drogon::utils::splitString(token, ".", true);
    if (parts.size() == 3)
    {
        try
        {
            Json::Reader reader;
            std::string payloadJson = base64UrlDecode(parts[1]);
            reader.parse(payloadJson, result);
        }
        catch (...)
        {
        }
    }
    return result;
}
