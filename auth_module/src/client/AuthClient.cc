#include "AuthClient.h"
#include <trantor/utils/Logger.h>
#include <chrono>

using namespace auth;

AuthClient::AuthClient(const std::string& baseUrl, bool useHttps)
    : _baseUrl(baseUrl)
{
    std::string scheme = useHttps ? "https://" : "http://";
    std::string fullUrl = scheme + baseUrl;
    
    _httpClient = drogon::HttpClient::newHttpClient(fullUrl);
    if (useHttps)
    {
        _httpClient->setCertPath("", "");
    }
}

void AuthClient::registerUser(const std::string& username,
                               const std::string& password,
                               const std::string& email,
                               SuccessCallback onSuccess,
                               ErrorCallback onError)
{
    Json::Value body;
    body["username"] = username;
    body["password"] = password;
    body["email"] = email;
    
    sendRequest("/api/auth/register", drogon::Post, body, onSuccess, onError);
}

void AuthClient::login(const std::string& username,
                        const std::string& password,
                        std::function<void(const LoginResult&)> onSuccess,
                        ErrorCallback onError)
{
    Json::Value body;
    body["username"] = username;
    body["password"] = password;
    
    sendRequest(
        "/api/auth/login",
        drogon::Post,
        body,
        [this, onSuccess, onError](const Json::Value& response) {
            if (response.isMember("data"))
            {
                const auto& data = response["data"];
                LoginResult result;
                result.token = data["token"].asString();
                result.expiresIn = data["expires_in"].asInt();
                
                if (data.isMember("user"))
                {
                    const auto& user = data["user"];
                    result.user.id = user["id"].asInt();
                    result.user.username = user["username"].asString();
                    result.user.email = user["email"].asString();
                }
                
                _token = result.token;
                onSuccess(result);
            }
            else
            {
                onError(500, "Invalid response format");
            }
        },
        onError
    );
}

void AuthClient::getUserInfo(const std::string& token,
                              std::function<void(const UserInfo&)> onSuccess,
                              ErrorCallback onError)
{
    sendRequest(
        "/api/auth/user",
        drogon::Get,
        Json::Value(),
        [onSuccess, onError](const Json::Value& response) {
            if (response.isMember("data"))
            {
                const auto& data = response["data"];
                UserInfo info;
                info.id = data["id"].asInt();
                info.username = data["username"].asString();
                info.email = data["email"].asString();
                info.createdAt = data["created_at"].asInt64();
                onSuccess(info);
            }
            else
            {
                onError(500, "Invalid response format");
            }
        },
        onError,
        token
    );
}

void AuthClient::setToken(const std::string& token)
{
    _token = token;
}

void AuthClient::sendRequest(const std::string& path,
                              drogon::HttpMethod method,
                              const Json::Value& body,
                              SuccessCallback onSuccess,
                              ErrorCallback onError,
                              const std::string& authToken)
{
    auto req = drogon::HttpRequest::newHttpJsonRequest(body);
    req->setMethod(method);
    req->setPath(path);
    
    if (!authToken.empty())
    {
        req->addHeader("Authorization", "Bearer " + authToken);
    }
    else if (!_token.empty())
    {
        req->addHeader("Authorization", "Bearer " + _token);
    }
    
    _httpClient->sendRequest(
        req,
        [this, onSuccess, onError](drogon::ReqResult result,
                                   const drogon::HttpResponsePtr& response) {
            handleResponse(result, response, onSuccess, onError);
        }
    );
}

void AuthClient::handleResponse(drogon::ReqResult result,
                                 const drogon::HttpResponsePtr& response,
                                 SuccessCallback onSuccess,
                                 ErrorCallback onError)
{
    if (result != drogon::ReqResult::Ok)
    {
        onError(static_cast<int>(result), "Request failed");
        return;
    }
    
    auto json = response->getJsonObject();
    if (!json)
    {
        onError(500, "Invalid JSON response");
        return;
    }
    
    int code = (*json).get("code", -1).asInt();
    if (code != 0)
    {
        std::string message = (*json).get("message", "Unknown error").asString();
        onError(code, message);
        return;
    }
    
    onSuccess(*json);
}
