#pragma once

#include <drogon/HttpClient.h>
#include <drogon/HttpRequest.h>
#include <drogon/HttpResponse.h>
#include <string>
#include <functional>
#include <json/json.h>
#include <memory>

namespace auth
{

struct UserInfo
{
    int id;
    std::string username;
    std::string email;
    int64_t createdAt;
};

struct LoginResult
{
    std::string token;
    int expiresIn;
    UserInfo user;
};

struct RegisterResult
{
    int id;
    std::string username;
    std::string email;
    int64_t createdAt;
};

class AuthClient
{
public:
    using SuccessCallback = std::function<void(const Json::Value&)>;
    using ErrorCallback = std::function<void(int, const std::string&)>;
    
    AuthClient(const std::string& baseUrl, bool useHttps = true);
    ~AuthClient() = default;
    
    void registerUser(const std::string& username,
                      const std::string& password,
                      const std::string& email,
                      SuccessCallback onSuccess,
                      ErrorCallback onError);
    
    void login(const std::string& username,
               const std::string& password,
               std::function<void(const LoginResult&)> onSuccess,
               ErrorCallback onError);
    
    void getUserInfo(const std::string& token,
                     std::function<void(const UserInfo&)> onSuccess,
                     ErrorCallback onError);
    
    void setToken(const std::string& token);
    const std::string& getToken() const { return _token; }
    
private:
    std::string _baseUrl;
    std::string _token;
    drogon::HttpClientPtr _httpClient;
    
    void sendRequest(const std::string& path,
                     drogon::HttpMethod method,
                     const Json::Value& body,
                     SuccessCallback onSuccess,
                     ErrorCallback onError,
                     const std::string& authToken = "");
    
    void handleResponse(drogon::ReqResult result,
                        const drogon::HttpResponsePtr& response,
                        SuccessCallback onSuccess,
                        ErrorCallback onError);
};

using AuthClientPtr = std::shared_ptr<AuthClient>;

}
