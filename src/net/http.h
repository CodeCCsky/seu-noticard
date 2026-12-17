/*
唯一一个发网络请求的模块
*/
#pragma once
#include <cstddef>
#include <string>
#include <map>
#include <memory>

namespace nc {
namespace http {

struct HttpResult {
    bool ok = false;           // 是否拿到了完整 HTTP 响应
    int status = 0;            // 状态码
    std::string body;          // utf-8 正文
    std::string error;         // 错误原因。ok==false 时非空
    std::string content_type;  // 响应头格式
    std::string charset;       // 源编码，空则按 utf-8 处理
    std::string final_url;     // 跟随重定向后的地址
};

struct HttpRequest {
    std::string method = "GET";                  // 请求方法，只支持GET/POST ，其他返回失败
    std::string url;                             // 绝对 http/https
    std::string body;                            // 请求体。POST 需要，GET 时忽略
    std::string content_type;                    // Content-Type 如 "application/json"
    std::string referer;                         // Referer 头，空表示不带
    std::map<std::string, std::string> headers;  // 其他自定义请求头，追加计算，不要和 Content-Type/Referer 冲突
    int timeout_ms = 0;                          // 超时时长，单位毫秒。0 表示使用默认值
    int max_retries = 5;                         // 最大重试次数，0 表示不重试
};

class Http {
public:
    Http(int timeout_ms = 20000, int rate_limit_ms = 3000);
    ~Http();

    HttpResult request(const HttpRequest& req);
    HttpResult get(const std::string& url, const std::string& referer = std::string());

private:
    struct Impl;
    std::unique_ptr<Impl> p_;
};

}  // namespace http
}  // namespace nc
