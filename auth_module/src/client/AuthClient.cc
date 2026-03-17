#include <drogon/drogon.h>
#include <iostream>
#include <string>
#include <json/json.h>

using namespace drogon;

/**
 * @brief 认证模块测试客户端
 * 
 * 用于测试认证服务的各种接口
 */
class AuthClient {
public:
    AuthClient(const std::string& baseUrl) : _baseUrl(baseUrl), _token("") {}
    
    /**
     * @brief 用户注册
     */
    void registerUser(const std::string& username, const std::string& password, 
                      const std::string& email) {
        std::cout << "\n=== Register User ===" << std::endl;
        std::cout << "Username: " << username << std::endl;
        
        Json::Value body;
        body["username"] = username;
        body["password"] = password;
        body["email"] = email;
        
        auto client = HttpClient::newHttpClient(_baseUrl);
        auto req = HttpRequest::newHttpJsonRequest(body);
        req->setMethod(Post);
        req->setPath("/api/auth/register");
        
        client->sendRequest(req, [this](ReqResult result, const HttpResponsePtr& resp) {
            if (result == ReqResult::Ok && resp) {
                std::cout << "Status: " << resp->getStatusCode() << std::endl;
                std::cout << "Response: " << resp->getBody() << std::endl;
            } else {
                std::cout << "Request failed: " << (int)result << std::endl;
            }
        });
    }
    
    /**
     * @brief 用户登录
     */
    void login(const std::string& username, const std::string& password) {
        std::cout << "\n=== Login ===" << std::endl;
        std::cout << "Username: " << username << std::endl;
        
        Json::Value body;
        body["username"] = username;
        body["password"] = password;
        
        auto client = HttpClient::newHttpClient(_baseUrl);
        auto req = HttpRequest::newHttpJsonRequest(body);
        req->setMethod(Post);
        req->setPath("/api/auth/login");
        
        client->sendRequest(req, [this](ReqResult result, const HttpResponsePtr& resp) {
            if (result == ReqResult::Ok && resp) {
                std::cout << "Status: " << resp->getStatusCode() << std::endl;
                std::cout << "Response: " << resp->getBody() << std::endl;
                
                // 解析并保存 token
                Json::Value json;
                Json::CharReaderBuilder reader;
                std::string errors;
                
                if (Json::parseFromStream(reader, resp->getBody(), &json, &errors)) {
                    if (json.isMember("data") && json["data"].isMember("token")) {
                        _token = json["data"]["token"].asString();
                        std::cout << "Token saved successfully" << std::endl;
                    }
                }
            } else {
                std::cout << "Request failed: " << (int)result << std::endl;
            }
        });
    }
    
    /**
     * @brief 获取当前用户信息
     */
    void getCurrentUser() {
        std::cout << "\n=== Get Current User ===" << std::endl;
        
        if (_token.empty()) {
            std::cout << "Error: No token available. Please login first." << std::endl;
            return;
        }
        
        auto client = HttpClient::newHttpClient(_baseUrl);
        auto req = HttpRequest::newHttpRequest();
        req->setMethod(Get);
        req->setPath("/api/auth/me");
        req->addHeader("Authorization", "Bearer " + _token);
        
        client->sendRequest(req, [](ReqResult result, const HttpResponsePtr& resp) {
            if (result == ReqResult::Ok && resp) {
                std::cout << "Status: " << resp->getStatusCode() << std::endl;
                std::cout << "Response: " << resp->getBody() << std::endl;
            } else {
                std::cout << "Request failed: " << (int)result << std::endl;
            }
        });
    }
    
    /**
     * @brief 访问受保护资源（测试中间件）
     */
    void accessProtectedResource(const std::string& path) {
        std::cout << "\n=== Access Protected Resource ===" << std::endl;
        std::cout << "Path: " << path << std::endl;
        
        if (_token.empty()) {
            std::cout << "Warning: No token available." << std::endl;
        }
        
        auto client = HttpClient::newHttpClient(_baseUrl);
        auto req = HttpRequest::newHttpRequest();
        req->setMethod(Get);
        req->setPath(path);
        
        if (!_token.empty()) {
            req->addHeader("Authorization", "Bearer " + _token);
        }
        
        client->sendRequest(req, [](ReqResult result, const HttpResponsePtr& resp) {
            if (result == ReqResult::Ok && resp) {
                std::cout << "Status: " << resp->getStatusCode() << std::endl;
                std::cout << "Response: " << resp->getBody() << std::endl;
            } else {
                std::cout << "Request failed: " << (int)result << std::endl;
            }
        });
    }
    
    void setToken(const std::string& token) {
        _token = token;
    }
    
    std::string getToken() const {
        return _token;
    }

private:
    std::string _baseUrl;
    std::string _token;
};

void printUsage(const char* program) {
    std::cout << "Usage: " << program << " <command> [options]" << std::endl;
    std::cout << "\nCommands:" << std::endl;
    std::cout << "  register <username> <password> <email>  Register a new user" << std::endl;
    std::cout << "  login <username> <password>             Login and get token" << std::endl;
    std::cout << "  me                                      Get current user info" << std::endl;
    std::cout << "  test                                    Run all tests" << std::endl;
    std::cout << "\nOptions:" << std::endl;
    std::cout << "  --url <url>                             Server URL (default: http://localhost:8080)" << std::endl;
    std::cout << "  --token <token>                         Use existing token" << std::endl;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }
    
    std::string baseUrl = "http://localhost:8080";
    std::string command = argv[1];
    std::string token;
    
    // 解析参数
    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--url" && i + 1 < argc) {
            baseUrl = argv[++i];
        } else if (arg == "--token" && i + 1 < argc) {
            token = argv[++i];
        }
    }
    
    AuthClient client(baseUrl);
    if (!token.empty()) {
        client.setToken(token);
    }
    
    if (command == "register") {
        if (argc < 5) {
            std::cout << "Error: register requires username, password, and email" << std::endl;
            return 1;
        }
        client.registerUser(argv[2], argv[3], argv[4]);
    } else if (command == "login") {
        if (argc < 4) {
            std::cout << "Error: login requires username and password" << std::endl;
            return 1;
        }
        client.login(argv[2], argv[3]);
    } else if (command == "me") {
        client.getCurrentUser();
    } else if (command == "test") {
        // 运行完整测试流程
        std::cout << "Running full test suite..." << std::endl;
        
        // 1. 注册用户
        client.registerUser("testuser", "testpass123", "test@example.com");
        
        // 等待请求完成
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        // 2. 登录
        client.login("testuser", "testpass123");
        
        // 等待请求完成
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        // 3. 获取用户信息
        client.getCurrentUser();
        
        // 等待请求完成
        std::this_thread::sleep_for(std::chrono::seconds(1));
        
        // 4. 测试无 token 访问
        client.accessProtectedResource("/api/protected/test");
    } else {
        std::cout << "Unknown command: " << command << std::endl;
        printUsage(argv[0]);
        return 1;
    }
    
    // 等待异步请求完成
    std::this_thread::sleep_for(std::chrono::seconds(2));
    
    return 0;
}
