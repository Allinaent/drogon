#pragma once

#include <drogon/HttpResponse.h>
#include <json/json.h>

namespace auth_module {
namespace utils {

/**
 * @brief HTTP 响应工具类
 * 
 * 提供统一的 JSON 响应格式
 */
class ResponseUtil {
public:
    // HTTP 状态码
    static constexpr int HTTP_OK = 200;
    static constexpr int HTTP_BAD_REQUEST = 400;
    static constexpr int HTTP_UNAUTHORIZED = 401;
    static constexpr int HTTP_FORBIDDEN = 403;
    static constexpr int HTTP_NOT_FOUND = 404;
    static constexpr int HTTP_INTERNAL_ERROR = 500;
    
    // 业务状态码
    static constexpr int CODE_SUCCESS = 0;
    static constexpr int CODE_INVALID_PARAM = 1001;
    static constexpr int CODE_USER_EXISTS = 1002;
    static constexpr int CODE_USER_NOT_FOUND = 1003;
    static constexpr int CODE_INVALID_PASSWORD = 1004;
    static constexpr int CODE_TOKEN_INVALID = 2001;
    static constexpr int CODE_TOKEN_EXPIRED = 2002;
    static constexpr int CODE_INTERNAL_ERROR = 5000;
    
    /**
     * @brief 创建成功响应
     * 
     * @param data 响应数据
     * @param message 成功消息
     * @return drogon::HttpResponsePtr HTTP响应对象
     */
    static drogon::HttpResponsePtr success(const Json::Value& data = Json::Value(), 
                                           const std::string& message = "success");
    
    /**
     * @brief 创建错误响应
     * 
     * @param httpStatus HTTP状态码
     * @param code 业务状态码
     * @param message 错误消息
     * @return drogon::HttpResponsePtr HTTP响应对象
     */
    static drogon::HttpResponsePtr error(int httpStatus, int code, const std::string& message);
    
    /**
     * @brief 创建参数错误响应
     */
    static drogon::HttpResponsePtr badRequest(const std::string& message);
    
    /**
     * @brief 创建未授权响应
     */
    static drogon::HttpResponsePtr unauthorized(const std::string& message);
    
    /**
     * @brief 创建服务器错误响应
     */
    static drogon::HttpResponsePtr internalError(const std::string& message);

private:
    /**
     * @brief 创建基础 JSON 响应
     */
    static drogon::HttpResponsePtr createJsonResponse(int httpStatus, const Json::Value& body);
};

} // namespace utils
} // namespace auth_module
