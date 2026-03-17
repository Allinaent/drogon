#pragma once

#include <json/json.h>
#include <drogon/HttpResponse.h>
#include <string>

namespace auth
{

class ApiResponse
{
public:
    static drogon::HttpResponsePtr success(const Json::Value& data, const std::string& message = "Success");
    static drogon::HttpResponsePtr error(int code, const std::string& message, drogon::HttpStatusCode statusCode = drogon::k400BadRequest);
    static drogon::HttpResponsePtr created(const Json::Value& data, const std::string& message = "Created");
    static drogon::HttpResponsePtr unauthorized(const std::string& message = "Unauthorized");
    static drogon::HttpResponsePtr serverError(const std::string& message = "Internal Server Error");
    
private:
    static Json::Value createResponseJson(int code, const std::string& message, const Json::Value& data = Json::Value());
};

}
