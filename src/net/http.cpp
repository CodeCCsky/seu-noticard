/*
WinHTTP 抓取
*/
#include "util/status.h"
#include "util/text.h"
#include "net/http.h"

#include <windows.h>
#include <winhttp.h>
#include <string>
#include <map>
#include <utility>
#include <vector>

namespace nc {
namespace http {

namespace {

const wchar_t kUserAgent[] =
    L"Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/158.0.0.0 "
    L"Safari/537.36";  // 伪装成 Chrome 浏览器，防止被 WAF 拦截

std::wstring utf8_to_wide(const std::string& s) {
    if (s.empty()) {
        return std::wstring();
    }
    const int n =
        ::MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);  // 先获取需要多少个字符
    if (n <= 0) {
        return std::wstring();
    }
    std::wstring out(static_cast<std::size_t>(n), L'\0');
    ::MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &out[0], n);
    return out;
}

std::string wide_to_utf8(const std::wstring& s) {
    if (s.empty()) {
        return std::string();
    }
    const int n = ::WideCharToMultiByte(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0, nullptr, nullptr);
    if (n <= 0) {
        return std::string();
    }
    std::string out(static_cast<std::size_t>(n), '\0');
    ::WideCharToMultiByte(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &out[0], n, nullptr, nullptr);
    return out;
}

bool decode_to_utf8(const std::string& charset, const std::string& input, std::string* output) {
    if (charset.empty() || charset == "utf-8" || charset == "utf8") {
        *output = input;
        return true;
    }
    UINT codepage = 0;
    if (charset == "gbk" || charset == "gb2312" || charset == "gb18030") {
        codepage = 936;
    } else {
        // 不支持的编码，直接返回原始数据
        // 理论上来说大概率不会出现，毕竟读的是中文官网（）
        *output = input;
        return true;
    }
    if (input.empty()) {
        output->clear();
        return true;
    }
    const int n = ::MultiByteToWideChar(codepage, 0, input.data(), static_cast<int>(input.size()), nullptr, 0);
    if (n <= 0) {
        return false;
    }
    std::wstring wide(static_cast<std::size_t>(n), L'\0');
    if (::MultiByteToWideChar(codepage, 0, input.data(), static_cast<int>(input.size()), &wide[0], n) <= 0) {
        return false;
    }
    *output = wide_to_utf8(wide);
    return true;
}

// WinHttp RAII 守卫
class WinHttpHandle {
public:
    explicit WinHttpHandle(HINTERNET value = nullptr) : h_(value) {}  // 防止隐式转换
    ~WinHttpHandle() {
        if (h_) ::WinHttpCloseHandle(h_);
    }
    WinHttpHandle(const WinHttpHandle&) = delete;
    WinHttpHandle& operator=(const WinHttpHandle&) = delete;

    void reset(HINTERNET value) {
        if (h_) ::WinHttpCloseHandle(h_);
        h_ = value;
    }
    HINTERNET get() const noexcept { return h_; }
    explicit operator bool() const noexcept { return h_ != nullptr; }

private:
    HINTERNET h_ = nullptr;
};

struct UrlParts {
    std::string host;
    std::string path;
    int port = 0;
    bool secure = false;  // http 时为 false，https 时为 true
};

Status parse_port(const std::string& s, int* out) {
    if (s.empty()) return Status::Error("parse_port: 端口字符串为空");

    int value = 0;
    for (char c : s) {
        if (c < '0' || c > '9') {
            return Status::Error("parse_port: 端口不是数字：" + s);
        }
        value = value * 10 + (c - '0');
        if (value > 65535) {
            return Status::Error("parse_port: 端口越界：" + s);
        }
    }
    if (value == 0) {
        return Status::Error("parse_port: 端口为 0：" + s);
    }
    *out = value;
    return Status::Ok();
}

Status parse_url(const std::string& url, UrlParts* out) {
    // 不用 WinHttpCrackUrl，因为有一大堆要小心的地方(c++错误机制之类的)，只是为了支持 IPv6、大小写和 xxx:xxx@xxx 格式
    // 但是这几种情况目前都遇不到，所以干脆直接手写解析器了

    if (out == nullptr) {
        return Status::Error("parse_url: out 为 nullptr");
    }

    const std::string kHttps = "https://";
    const std::string kHttp = "http://";

    // 解析协议
    std::size_t begin = 0;
    if (url.compare(0, kHttps.size(), kHttps) == 0) {
        out->secure = true;
        begin = kHttps.size();
    } else if (url.compare(0, kHttp.size(), kHttp) == 0) {
        out->secure = false;
        begin = kHttp.size();
    } else {
        return Status::Error("parse_url: 未知协议的 URL，parse_url 只支持 http/https：" + url);
    }

    const std::size_t end = url.find_first_of("/?#", begin);
    const std::string authority = url.substr(begin, (end == std::string::npos) ? std::string::npos : end - begin);
    // 要记得写检测！否则还需要在 parse_url 外兜底，或者根本不能发现是 URL 的问题
    if (authority.empty()) {
        return Status::Error("parse_url: 缺少主机名: " + url);
    }
    if (authority.find('@') != std::string::npos || authority.find('[') != std::string::npos) {
        return Status::Error("parse_url: 不支持的用户名或者 IPv6 地址: " + url);
    }

    // 解析 host 和端口
    std::string host = authority;
    int port = 0;
    const std::size_t colon = authority.rfind(':');
    if (colon != std::string::npos) {
        host = authority.substr(0, colon);
        Status port_parse_status = parse_port(authority.substr(colon + 1), &port);
        if (!port_parse_status) {
            return Status::Error("parse_url: 在解析 URL 时出错: \n" + port_parse_status.msg);
        }
    } else {
        port = out->secure ? 443 : 80;
    }
    out->port = port;
    // 要记得写检测！！理由和上面那处检测一样
    if (host.empty()) {
        return Status::Error("parse_url: 主机名为空：" + url);
    }
    out->host = text::lower_ascii(host);

    // 解析 path
    std::string path = (end == std::string::npos) ? std::string() : url.substr(end);
    std::size_t hash_pos = path.find('#');
    if (hash_pos != std::string::npos) {
        path.resize(hash_pos);
    }
    if (path.empty() || path[0] != '/') {
        path = '/' + path;
    }
    out->path = path;

    return Status::Ok();
}

std::string last_error_message(const char* what) {
    const DWORD error_code = ::GetLastError();  // 优先取系统错误码，防止被别的 win32 操作挤掉
    wchar_t buffer[512];                        // 1KB 缓冲区
    const DWORD size = ::FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, error_code,
                                        0, buffer, 512, nullptr);
    std::string message = (size > 0) ? wide_to_utf8(std::wstring(buffer, size)) : "未知错误";

    return std::string(what) + " 失败，错误码：" + std::to_string(error_code) + "，错误信息：" + text::trim(message);
}

// 响应处理...

bool query_header(HINTERNET h, DWORD index, std::string* out) {
    // 读取响应头

    DWORD header_size = 0;
    // 先获取 Content-Type 头的长度
    ::WinHttpQueryHeaders(h, index, WINHTTP_HEADER_NAME_BY_INDEX, nullptr, &header_size, WINHTTP_NO_HEADER_INDEX);

    if (header_size == 0) {
        // 没有 Content-Type 头，直接返回空字符串
        out->clear();
        return true;
    }

    std::wstring wide_content_type(header_size / sizeof(wchar_t), L'\0');
    if (!::WinHttpQueryHeaders(h, index, WINHTTP_HEADER_NAME_BY_INDEX, &wide_content_type[0], &header_size,
                               WINHTTP_NO_HEADER_INDEX)) {
        out->clear();
        return false;
    }
    *out = wide_to_utf8(std::wstring(wide_content_type.c_str()));  // 这里转成 C 串又转回 wstring 是为了去掉末尾的 '\0'
    return true;
}

bool query_option_str(HINTERNET h, DWORD option, std::string* out) {
    // 读取响应选项字符串
    DWORD option_size = 0;
    ::WinHttpQueryOption(h, option, nullptr, &option_size);

    if (option_size == 0) {
        out->clear();
        return true;
    }

    std::wstring wide_content_type(option_size / sizeof(wchar_t), L'\0');
    if (!::WinHttpQueryOption(h, option, &wide_content_type[0], &option_size)) {
        out->clear();
        return false;
    }
    *out = wide_to_utf8(std::wstring(wide_content_type.c_str()));  // 同样防止末尾 '\0'
    return true;
}

HttpResult send_once(HINTERNET session, const HttpRequest& req, const UrlParts& url_parts, int default_timeout_ms) {
    HttpResult result;
    result.ok = false;  // 默认失败

    const std::wstring host_w = utf8_to_wide(url_parts.host);
    const std::wstring path_w = utf8_to_wide(url_parts.path);
    const std::wstring method_w = utf8_to_wide(req.method);
    const std::wstring referer_w = utf8_to_wide(req.referer);
    if (host_w.empty() || path_w.empty() || method_w.empty()) {
        result.error = "host/path/method 转宽字符失败";
        return result;
    }

    // 这一步还未联网，只是记录主机和端口
    WinHttpHandle connect(::WinHttpConnect(session, host_w.c_str(), static_cast<INTERNET_PORT>(url_parts.port), 0));
    if (!connect) {
        result.error = last_error_message("WinHttpConnect");
        return result;
    }

    // 请求对象
    WinHttpHandle request(::WinHttpOpenRequest(connect.get(), method_w.c_str(), path_w.c_str(), nullptr,
                                               referer_w.empty() ? WINHTTP_NO_REFERER : referer_w.c_str(),
                                               WINHTTP_DEFAULT_ACCEPT_TYPES,
                                               url_parts.secure ? WINHTTP_FLAG_SECURE : 0));
    if (!request) {
        result.error = last_error_message("WinHttpOpenRequest");
        return result;
    }

    // 设置总是跟随重定向。之前都没测试到会重定向的网址，搞到全列表爬虫的时候才发现没设置重定向策略......
    DWORD redirect_policy = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    if (!::WinHttpSetOption(request.get(), WINHTTP_OPTION_REDIRECT_POLICY, &redirect_policy, sizeof(redirect_policy))) {
        result.error = last_error_message("WinHttpSetOption(redirect)");
        return result;
    }

    // 设置超时
    const int timeout_ms = (req.timeout_ms > 0) ? req.timeout_ms : default_timeout_ms;
    ::WinHttpSetTimeouts(request.get(), timeout_ms, timeout_ms, timeout_ms, timeout_ms);

    // 内置头
    if (!::WinHttpAddRequestHeaders(request.get(), L"Accept-Encoding: identity", static_cast<DWORD>(-1),
                                    WINHTTP_ADDREQ_FLAG_ADD)) {
        result.error = last_error_message("WinHttpAddRequestHeaders");
        return result;
    }

    // Content-Type
    if (!req.content_type.empty()) {
        const std::wstring content_type_header = utf8_to_wide("Content-Type: " + req.content_type);
        if (!::WinHttpAddRequestHeaders(request.get(), content_type_header.c_str(), static_cast<DWORD>(-1),
                                        WINHTTP_ADDREQ_FLAG_ADD)) {
            result.error = last_error_message("WinHttpAddRequestHeaders");
            return result;
        }
    }

    // 自定义头
    // 懒得写一长串了，还是 auto 好用（）
    for (const auto& header : req.headers) {
        const std::wstring header_line = utf8_to_wide(header.first + ": " + header.second);
        if (!::WinHttpAddRequestHeaders(request.get(), header_line.c_str(), static_cast<DWORD>(-1),
                                        WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE)) {
            result.error = last_error_message("WinHttpAddRequestHeaders");
            return result;
        }
    }

    // 请求体发送
    LPVOID body_ptr = WINHTTP_NO_REQUEST_DATA;
    DWORD body_size = 0;
    if (req.method == "POST" && !req.body.empty()) {
        body_ptr = const_cast<char*>(req.body.data());  // WinHttp 只读，但需要 LPVOID 类型
        body_size = static_cast<DWORD>(req.body.size());
    }

    if (!WinHttpSendRequest(request.get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0, body_ptr, body_size, body_size, 0)) {
        result.error = last_error_message("WinHttpSendRequest");
        return result;
    }

    // 接收响应
    if (!::WinHttpReceiveResponse(request.get(), nullptr)) {
        result.error = last_error_message("WinHttpReceiveResponse");
        return result;
    }

    DWORD status_code = 0;
    DWORD status_code_size = sizeof(status_code);
    if (!::WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                               WINHTTP_HEADER_NAME_BY_INDEX, &status_code, &status_code_size,
                               WINHTTP_NO_HEADER_INDEX)) {
        result.error = last_error_message("WinHttpQueryHeaders");
        return result;
    }

    result.status = static_cast<int>(status_code);

    // 读 Content-Type
    std::string content_type;
    if (!query_header(request.get(), WINHTTP_QUERY_CONTENT_TYPE,
                      &content_type)) {  // 一定要检查传的 index 对不对，之前写成 WINHTTP_HEADER_NAME_BY_INDEX
                                         // 老是在转编码的时候有问题，找了老半天...
        content_type.clear();            // 失败不影响整个响应，直接留空
    }
    result.content_type = content_type;

    // 读 charset
    std::string charset_lower = text::lower_ascii(result.content_type);
    std::size_t charset_pos = charset_lower.find("charset=");
    if (charset_pos != std::string::npos) {
        std::string charset = result.content_type.substr(charset_pos + 8);  // "charset=" 8 个字符
        std::size_t semicolon_pos = charset.find(';');
        if (semicolon_pos != std::string::npos) {
            charset = charset.substr(0, semicolon_pos);
        }
        charset = text::trim(charset);  // 删除多余空格
        if (charset.size() >= 2 && charset[0] == '"' && charset[charset.size() - 1] == '"') {
            charset = charset.substr(1, charset.size() - 2);  // 去掉引号
        }
        result.charset = text::lower_ascii(charset);  // 转为小写
    }

    // 重定向
    std::string final_url;
    if (!query_option_str(request.get(), WINHTTP_OPTION_URL, &final_url)) {
        final_url.clear();  // 同 Content-Type 处理
    }
    result.final_url = final_url;

    // 读正文
    const std::size_t kMaxBodySize = 8 * 1024 * 1024;  // 最大 8MB
    while (true) {
        DWORD available = 0;
        if (!::WinHttpQueryDataAvailable(request.get(), &available)) {
            result.error = last_error_message("WinHttpQueryDataAvailable");
            return result;
        }
        if (available == 0) {
            break;  // 没有更多数据
        }
        char buffer[8192];  // 8KB 缓冲区
        const DWORD to_read = (available < sizeof(buffer)) ? available : static_cast<DWORD>(sizeof(buffer));
        DWORD read = 0;

        if (!::WinHttpReadData(request.get(), buffer, to_read, &read)) {
            result.error = last_error_message("WinHttpReadData");
            return result;
        }
        if (read == 0) {
            break;
        }
        result.body.append(buffer, read);

        if (result.body.size() > kMaxBodySize) {
            result.error = "响应体过大，超过 8MB";
            return result;
        }
    }
    std::string utf8_body;
    if (!decode_to_utf8(result.charset, result.body, &utf8_body)) {
        result.error = "正文解码失败，charset=" + result.charset;
        return result;
    }
    result.body = utf8_body;

    // ok = 拿到完整响应
    // 上面任何一步失败都会直接返回错误
    // 但也有可能出现 status 有值、其他步失败的情况，所以 status 有值但 ok=0 是正常的
    result.ok = true;
    return result;
}

bool need_retry(const HttpResult& result, const HttpRequest& req, int retry_count) {
    if (retry_count >= req.max_retries) {
        return false;  // 超过最大重试次数
    }

    // 没拿到完整回复（网络层错误），需要重试
    if (!result.ok) {
        return true;
    }
    // 429 被限流，等一会再重试
    if (result.status == 429) {
        return true;
    }
    // 5xx 服务器错误，可能是临时故障，重试
    if (result.status >= 500 && result.status < 600) {
        return true;
    }
    // 403 被 WAF 拒绝，GET 重试，POST 不重试，避免重复提交
    if (result.status == 403 && req.method == "GET") {
        return true;
    }
    return false;
}

}  // namespace

struct Http::Impl {
public:
    Impl(int timeout, int rate_limit) : timeout_ms(timeout), rate_limit_ms(rate_limit) {
        session.reset(::WinHttpOpen(kUserAgent,  // 虽然理论上我们可以遵守一下 robots.txt 这个君子协议
                                                 // 但是很可惜教务处官网甚至没有 robots.txt
                                                 // 而且只要 UserAgent 有不对就容易被 WAF 拦...
                                    WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,  // 等于填 0 ，使用系统代理
                                    WINHTTP_NO_PROXY_NAME,    // 这里和填 NULL 是一样的，填这个单纯是为了可读性
                                    WINHTTP_NO_PROXY_BYPASS,  // 同上
                                    0));                      // 同步模式

        if (session) {
            ::WinHttpSetTimeouts(session.get(), timeout_ms, timeout_ms, timeout_ms,
                                 timeout_ms);  // 每个 int 分别对应解析、连接、发送、接收四个阶段
        }
    }

    WinHttpHandle session;  // WinHttpOpen 的句柄
    int timeout_ms = 20000;
    int rate_limit_ms = 3000;
    std::map<std::string, unsigned long long> last_ms;  // host 上次请求的时刻
};

Http::Http(int timeout_ms, int rate_limit_ms) : p_(std::make_unique<Impl>(timeout_ms, rate_limit_ms)) {}

// 析构必须要写在 cpp 里，否则会因为类还不完整 (Impl 只有声明没有定义) 而报错
Http::~Http() = default;

HttpResult Http::get(const std::string& url,
                     const std::string& referer) {  // 记得这里 referer 不能写默认值，否则会重复定义！
    HttpRequest req;
    req.url = url;
    req.method = "GET";
    req.referer = referer;

    return Http::request(req);
}

HttpResult Http::request(const HttpRequest& req) {
    HttpResult result;
    result.ok = false;

    if (!p_ || !p_->session) {
        result.error = "WinHttpOpen 失败";
        return result;
    }

    if (req.method != "GET" && req.method != "POST") {
        result.error = "不支持的 method";
        return result;
    }

    UrlParts url_parts;
    Status parse_status = parse_url(req.url, &url_parts);
    if (!parse_status) {
        result.error = parse_status.msg;
        return result;
    }

    for (int i = 0; i <= req.max_retries; i++) {
        // 节流
        const unsigned long long now_ms = static_cast<unsigned long long>(::GetTickCount64());
        std::map<std::string, unsigned long long>::iterator last_it = p_->last_ms.find(url_parts.host);
        if (last_it != p_->last_ms.end()) {
            const unsigned long long last_ms = last_it->second;
            const unsigned long long interval_time_ms = now_ms - last_ms;  // 距离上次请求的间隔时间
            if (interval_time_ms < static_cast<unsigned long long>(p_->rate_limit_ms)) {
                ::Sleep(static_cast<DWORD>(static_cast<unsigned long long>(p_->rate_limit_ms) - interval_time_ms));
            }
        }
        p_->last_ms[url_parts.host] = static_cast<unsigned long long>(::GetTickCount64());  // 更新最后请求时间

        result = send_once(p_->session.get(), req, url_parts, p_->timeout_ms);
        if (!need_retry(result, req, i)) {
            break;
        }
    }
    return result;
}

// TODO

}  // namespace http
}  // namespace nc
