#include <drogon/drogon.h>
#include <iostream>
#include <string>

using namespace drogon;

void testRegister(const HttpClientPtr &client);
void testLogin(const HttpClientPtr &client);
void testProtectedEndpoint(const HttpClientPtr &client, const std::string &token);

std::string g_token;

int main()
{
    auto client = HttpClient::newHttpClient("http://127.0.0.1:8848");
    client->enableCookies(true);

    std::cout << "=== Drogon JWT Auth Test Client ===" << std::endl;
    std::cout << "1. Testing /api/auth/register..." << std::endl;
    testRegister(client);

    app().getLoop()->runAfter(2, [client]() {
        std::cout << "\n2. Testing /api/auth/login..." << std::endl;
        testLogin(client);
    });

    app().getLoop()->runAfter(4, [client]() {
        if (!g_token.empty()) {
            std::cout << "\n3. Testing protected endpoint with token..." << std::endl;
            testProtectedEndpoint(client, g_token);
        }
    });

    app().getLoop()->runAfter(6, []() {
        std::cout << "\n=== All tests completed ===" << std::endl;
        app().quit();
    });

    app().run();
    return 0;
}

void testRegister(const HttpClientPtr &client)
{
    Json::Value json;
    json["username"] = "testuser";
    json["password"] = "testpass123";
    json["email"] = "test@example.com";

    auto req = HttpRequest::newHttpJsonRequest(json);
    req->setMethod(Post);
    req->setPath("/api/auth/register");

    client->sendRequest(req, [](ReqResult result, const HttpResponsePtr &response) {
        if (result != ReqResult::Ok) {
            std::cout << "Register request failed: " << result << std::endl;
            return;
        }
        std::cout << "Status: " << response->getStatusCode() << std::endl;
        std::cout << "Response: " << response->getBody() << std::endl;
    });
}

void testLogin(const HttpClientPtr &client)
{
    Json::Value json;
    json["username"] = "testuser";
    json["password"] = "testpass123";

    auto req = HttpRequest::newHttpJsonRequest(json);
    req->setMethod(Post);
    req->setPath("/api/auth/login");

    client->sendRequest(req, [](ReqResult result, const HttpResponsePtr &response) {
        if (result != ReqResult::Ok) {
            std::cout << "Login request failed: " << result << std::endl;
            return;
        }
        std::cout << "Status: " << response->getStatusCode() << std::endl;
        std::cout << "Response: " << response->getBody() << std::endl;
        
        if (response->getStatusCode() == k200OK) {
            auto json = response->getJsonObject();
            if (json && json->isMember("token")) {
                g_token = (*json)["token"].asString();
                std::cout << "Token received: " << g_token.substr(0, 50) << "..." << std::endl;
            }
        }
    });
}

void testProtectedEndpoint(const HttpClientPtr &client, const std::string &token)
{
    auto req = HttpRequest::newHttpRequest();
    req->setMethod(Get);
    req->setPath("/api/protected/test");
    req->addHeader("Authorization", "Bearer " + token);

    client->sendRequest(req, [](ReqResult result, const HttpResponsePtr &response) {
        if (result != ReqResult::Ok) {
            std::cout << "Protected request failed: " << result << std::endl;
            return;
        }
        std::cout << "Status: " << response->getStatusCode() << std::endl;
        std::cout << "Response: " << response->getBody() << std::endl;
    });
}
