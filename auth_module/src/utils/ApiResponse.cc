#include "ApiResponse.h"

using namespace auth;

drogon::HttpResponsePtr ApiResponse::success(const Json::Value& data, const std::string& message)
{
    Json::Value response = createResponseJson(0, message, data);
    auto resp = drogon::HttpResponse::newHttpJsonResponse(response);
    resp->setStatusCode(drogon::k200OK);
    return resp;
}

drogon::HttpResponsePtr ApiResponse::error(int code, const std::string& message, drogon::HttpStatusCode statusCode)
{
    Json::Value response = createResponseJson(code, message);
    auto resp = drogon::HttpResponse::newHttpJsonResponse(response);
    resp->setStatusCode(statusCode);
    return resp;
}

drogon::HttpResponsePtr ApiResponse::created(const Json::Value& data, const std::string& message)
{
    Json::Value response = createResponseJson(0, message, data);
    auto resp = drogon::HttpResponse::newHttpJsonResponse(response);
    resp->setStatusCode(drogon::k201Created);
    return resp;
}

drogon::HttpResponsePtr ApiResponse::unauthorized(const std::string& message)
{
    return error(401, message, drogon::k401Unauthorized);
}

drogon::HttpResponsePtr ApiResponse::serverError(const std::string& message)
{
    return error(500, message, drogon::k500InternalServerError);
}

Json::Value ApiResponse::createResponseJson(int code, const std::string& message, const Json::Value& data)
{
    Json::Value response;
    response["code"] = code;
    response["message"] = message;
    if (!data.isNull())
    {
        response["data"] = data;
    }
    return response;
}
