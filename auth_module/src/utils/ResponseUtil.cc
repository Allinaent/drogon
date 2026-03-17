#include "utils/ResponseUtil.h"
#include <drogon/drogon.h>

namespace auth_module {
namespace utils {

drogon::HttpResponsePtr ResponseUtil::success(const Json::Value& data, const std::string& message) {
    Json::Value body;
    body["code"] = CODE_SUCCESS;
    body["message"] = message;
    body["data"] = data;
    
    return createJsonResponse(HTTP_OK, body);
}

drogon::HttpResponsePtr ResponseUtil::error(int httpStatus, int code, const std::string& message) {
    Json::Value body;
    body["code"] = code;
    body["message"] = message;
    body["data"] = Json::Value();
    
    return createJsonResponse(httpStatus, body);
}

drogon::HttpResponsePtr ResponseUtil::badRequest(const std::string& message) {
    return error(HTTP_BAD_REQUEST, CODE_INVALID_PARAM, message);
}

drogon::HttpResponsePtr ResponseUtil::unauthorized(const std::string& message) {
    return error(HTTP_UNAUTHORIZED, CODE_TOKEN_INVALID, message);
}

drogon::HttpResponsePtr ResponseUtil::internalError(const std::string& message) {
    return error(HTTP_INTERNAL_ERROR, CODE_INTERNAL_ERROR, message);
}

drogon::HttpResponsePtr ResponseUtil::createJsonResponse(int httpStatus, const Json::Value& body) {
    Json::StreamWriterBuilder writer;
    writer["emitUTF8"] = true;
    std::string jsonStr = Json::writeString(writer, body);
    
    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(static_cast<drogon::HttpStatusCode>(httpStatus));
    resp->setContentTypeCode(drogon::CT_APPLICATION_JSON);
    resp->setBody(jsonStr);
    
    // 添加 CORS 头
    resp->addHeader("Access-Control-Allow-Origin", "*");
    resp->addHeader("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
    resp->addHeader("Access-Control-Allow-Headers", "Content-Type, Authorization");
    
    return resp;
}

} // namespace utils
} // namespace auth_module
