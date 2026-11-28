/*
WinHTTP 抓取
*/
#include "util/status.h"
#include "util/text.h"
#include "net/http.h"

#include <windows.h>
#include <winhttp.h>
#include <algorithm>
#include <cctype>
#include <string>
#include <utility>
#include <vector>

namespace nc {
namespace http {

namespace {

constexpr int kDefaultTimeoutMs = 20000;   // 20 秒超时
constexpr int kDefaultRateLimitMs = 3000;  // 3s/次速率限制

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

// WinHttp RALL 守卫
class WinHttpHandle {
public:
    explicit WinHttpHandle(HINTERNET value) : h(value) {}  // 防止隐式转换
    ~WinHttpHandle() {
        if (h) ::WinHttpCloseHandle(h);
    }
    WinHttpHandle(const WinHttpHandle&) = delete;
    WinHttpHandle& operator=(const WinHttpHandle&) = delete;

    void reset(HINTERNET value) {
        if (h) ::WinHttpCloseHandle(h);
        h = value;
    }
    HINTERNET get() const noexcept { return h; }
    explicit operator bool() const noexcept { return h != nullptr; }

private:
    HINTERNET h = nullptr;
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
    // 要记得写检测！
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
    // 要记得写检测！！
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

// 响应处理

// TODO

}  // namespace

class Http::Impl {
    // TODO
};

// TODO

}  // namespace http
}  // namespace nc
