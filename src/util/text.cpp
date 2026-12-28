
#include "util/text.h"

#include <algorithm>
#include <cctype>
#include <string>
#include <cstdint>
#include <utility>
#include <cstdio>

#include "util/html_scan.h"

namespace nc {
namespace text {

namespace {

bool is_block_tag(const std::string& name) {
    return name == "br" || name == "/div" || name == "/p" || name == "/td" || name == "/tr" || name == "/li" ||
           name == "/h1" || name == "/h2" || name == "/h3" || name == "/h4" || name == "/h5" || name == "/h6" ||
           name == "/table" || name == "/section" || name == "/article";
}

const std::pair<std::string, std::uint32_t> kEntities[] = {
    {"&amp;", static_cast<std::uint32_t>('&')},
    {"&lt;", static_cast<std::uint32_t>('<')},
    {"&gt;", static_cast<std::uint32_t>('>')},
    {"&quot;", static_cast<std::uint32_t>('"')},
    {"&apos;", static_cast<std::uint32_t>('\'')},
    {"&nbsp;", static_cast<std::uint32_t>(' ')},  // ASCII 空格，不是 U+00A0
    {"&mdash;", 0x2014u},
    {"&ndash;", 0x2013u},
    {"&hellip;", 0x2026u},
    {"&middot;", 0x00B7u}};

void append_utf8(std::string& out, std::uint32_t cp) {
    // 把 Unicode 码点转换到 UTF-8
    if (cp <= 0x7F) {  // 1 字节
        out.push_back(static_cast<char>(cp));
    } else if (cp <= 0x7FF) {  // 2 字节
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp <= 0xFFFF) {  // 3 字节
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {  // 4 字节
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

inline int hex_digit(char c) {
    if (c >= '0' && c <= '9') return static_cast<int>(c - '0');
    if (c >= 'a' && c <= 'f') return static_cast<int>(c - 'a' + 10);
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

inline int dec_digit(char c) {
    if (c >= '0' && c <= '9') return static_cast<int>(c - '0');
    return -1;
}

}  // namespace

std::string lower_ascii(const std::string& s) {
    // 这是临时的
    // 防止 locale 导致一些映射错误，直接手写而不是用 tolower
    std::string out = s;
    for (std::size_t i = 0; i < out.size(); i++) {
        if (out[i] >= 'A' && out[i] <= 'Z') {
            out[i] = static_cast<char>(out[i] - 'A' + 'a');
        }
    }
    return out;
}

std::string upper_ascii(const std::string& s) {
    // 这是临时的
    // 防止 locale 导致一些映射错误，直接手写而不是用 tolower
    std::string out = s;
    for (std::size_t i = 0; i < out.size(); i++) {
        if (out[i] >= 'a' && out[i] <= 'z') {
            out[i] = static_cast<char>(out[i] - 'a' + 'A');
        }
    }
    return out;
}

std::string trim(const std::string& s) {
    // 临时代码
    // 去除首尾空格
    if (s.empty()) {
        return s;
    }
    std::size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        start++;
    }
    std::size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        end--;
    }
    return s.substr(start, end - start);
}

// std::string decode_entities(const std::string& s) {}

std::string strip_tags(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    std::size_t i = 0;
    while (i < s.size()) {
        if (s[i] != '<') {  // 从 '<' 开始
            out += s[i];
            i++;
            continue;
        }

        // 处理注释
        if (i + 4 <= s.size() && s.compare(i, 4, "<!--") == 0) {
            std::size_t comment_end_pos = s.find("-->", i + 4);
            if (comment_end_pos == std::string::npos) {
                break;
            }
            i = comment_end_pos + 3;
            continue;
        }

        // 找 '>'
        std::size_t gt_pos = scan::find_tag_end(s, i + 1);  //
        if (gt_pos == std::string::npos) {
            out += '<';  // 不是标签，按普通字符处理
            i++;
            continue;
        }

        std::string name = scan::tag_name(s, i + 1, gt_pos);
        if (name == "script" || name == "style") {  // 找到的是 JS 脚本或样式，直接跳过
            // 找结束标签
            std::size_t close_tag_pos = s.find("</", gt_pos + 1);
            while (close_tag_pos != std::string::npos) {
                std::size_t close_tag_end_pos = scan::find_tag_end(s, close_tag_pos + 1);
                if (close_tag_end_pos == std::string::npos) {
                    close_tag_pos = std::string::npos;
                    break;
                }
                if (scan::tag_name(s, close_tag_pos + 1, close_tag_end_pos) == "/" + name) {
                    gt_pos = close_tag_end_pos;
                    break;
                }
                close_tag_pos = s.find("</", close_tag_end_pos + 1);
            }

            if (close_tag_pos == std::string::npos) {  // 找不到结束标签，直接丢弃
                break;
            }
            if (gt_pos == std::string::npos) {  // 结束标签没闭合，直接丢弃
                break;
            }
        } else if (is_block_tag(name)) {
            if (!out.empty()) {
                out += '\n';
            }
        }
        i = gt_pos + 1;
    }

    // 压缩空格等，保留换行
    std::string res;
    res.reserve(out.size());
    bool pre_is_space = false;  // 记录上一个字符是否是空白，用于压缩空格
    int run_newline = 0;        // 记录自上一个普通字符以来，已经输出了几个换行。换行也算空白！
    for (std::size_t j = 0; j < out.size(); j++) {
        char c = out[j];
        if (c == ' ' || c == '\t' || c == '\r') {
            if (!pre_is_space) {
                res += ' ';
            }
            pre_is_space = true;
        } else if (c == '\n') {
            if (run_newline < 2) {
                if (!res.empty() && res.back() == ' ') {
                    res.pop_back();
                }
                res += '\n';
                run_newline++;
            }
            pre_is_space = true;
        } else {
            // 普通字符
            res += c;
            pre_is_space = false;
            run_newline = 0;
        }
    }

    return trim(res);
}

std::string decode_entities(const std::string& s) {
    std::string out;
    out.reserve(s.size());

    std::size_t n = s.size();
    std::size_t i = 0;

    while (i < s.size()) {
        if (s[i] != '&') {
            out.push_back(s[i]);
            i++;
            continue;
        }

        bool replaced = false;

        // 命名实体
        for (const auto& e : kEntities) {
            std::size_t len = e.first.size();
            if (i + len <= n && s.compare(i, len, e.first) == 0) {
                append_utf8(out, e.second);
                i += len;
                replaced = true;
                break;
            }
        }

        if (replaced) continue;

        // 数字实体
        if (i + 1 < n && s[i + 1] == '#') {
            std::size_t j = i + 2;
            bool is_hex = false;

            if (j < n && (s[j] == 'x' || s[j] == 'X')) {
                is_hex = true;
                j++;
            }

            size_t digit_start = j;
            const std::uint32_t base = is_hex ? 16 : 10;
            std::uint32_t value = 0;
            bool too_large = false;
            for (; j < n; j++) {
                const int d = is_hex ? hex_digit(s[j]) : dec_digit(s[j]);
                if (d < 0) {
                    break;
                }

                if (!too_large) {
                    // 检查是否超过上限 0x10FFFF
                    if (value > (0x10FFFFu - static_cast<std::uint32_t>(d)) / base) {
                        too_large = true;
                    } else {
                        value = value * base + static_cast<std::uint32_t>(d);
                    }
                }
            }
            if ((j > digit_start) &&                       // 至少有一位数字
                (j < n && s[j] == ';') &&                  // 紧跟着 ';'
                !(value >= 0xD800u && value <= 0xDFFFu) &&  // 不是 UTF-16 代理区
                !too_large && value <= 0x10FFFFu) {
                append_utf8(out, value);
                i = j + 1;
                continue;
            }
        }
        out.push_back('&');
        i++;
    }
    return out;
}

std::string truncate_utf8(const std::string& s, std::size_t max_cp) {
    std::size_t count = 0;
    for (std::size_t i = 0; i < s.size(); i++) {
        unsigned char b = static_cast<unsigned char>(s[i]);
        if ((b & 0xC0) != 0x80) {
            if (count == max_cp) {
                return s.substr(0, i);
            }
            ++count;
        }
    }
    return s;
}

std::string json_escape(const std::string& s){
    std::string out;
    for(std::size_t i = 0; i<s.size();i++){
        unsigned char c = static_cast<unsigned char>(s[i]);
        switch (c)
        {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b"; break;
        case '\f': out += "\\f"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if(c<0x20){
                char buf[7];
                std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned>(c));
                out+=buf;
            }else{
                out.push_back(c);
            }
        }
    }
    return out;
}


}  // namespace text
}  // namespace nc
