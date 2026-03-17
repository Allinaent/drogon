#include <drogon/drogon.h>
#include <trantor/utils/Logger.h>
#include "controllers/AuthController.h"
#include "middleware/JwtMiddleware.h"

int main()
{
    LOG_INFO << "Starting Drogon Auth Server...";
    
    app().addListener("127.0.0.1", 9080);
    app().addListener("127.0.0.1", 9443, true, "certs/server.crt", "certs/server.key");
    
    app().createDbClient("sqlite3", "", 0, "", "", "", 1, "auth.db", "default", false);
    
    app().registerHandler(
        "/",
        [](const drogon::HttpRequestPtr& req,
           std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
            Json::Value response;
            response["message"] = "Welcome to Drogon Auth API";
            response["version"] = "1.0.0";
            response["endpoints"]["register"] = "/api/auth/register";
            response["endpoints"]["login"] = "/api/auth/login";
            response["endpoints"]["user"] = "/api/auth/user";
            
            auto resp = drogon::HttpResponse::newHttpJsonResponse(response);
            callback(resp);
        },
        {drogon::Get}
    );
    
    app().registerHandler(
        "/health",
        [](const drogon::HttpRequestPtr& req,
           std::function<void(const drogon::HttpResponsePtr&)>&& callback) {
            Json::Value response;
            response["status"] = "healthy";
            response["timestamp"] = std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::system_clock::now().time_since_epoch()
            ).count();
            
            auto resp = drogon::HttpResponse::newHttpJsonResponse(response);
            callback(resp);
        },
        {drogon::Get}
    );
    
    app().registerPreRoutingAdvice(
        [](const drogon::HttpRequestPtr& req) {
            static bool initialized = false;
            if (!initialized)
            {
                auto db = app().getDbClient();
                if (db)
                {
                    db->execSqlSync(
                        "CREATE TABLE IF NOT EXISTS users ("
                        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                        "username VARCHAR(50) NOT NULL UNIQUE, "
                        "password VARCHAR(255) NOT NULL, "
                        "email VARCHAR(100) NOT NULL UNIQUE, "
                        "created_at BIGINT NOT NULL, "
                        "updated_at BIGINT NOT NULL"
                        ")"
                    );
                    LOG_INFO << "Database tables initialized";
                }
                initialized = true;
            }
        }
    );
    
    LOG_INFO << "Server running on https://localhost:8443";
    
    app().run();
    
    return 0;
}
