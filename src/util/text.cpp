
#include "util/text.h"

#include <algorithm>
#include <cctype>
#include <string>

namespace nc {
namespace text {

namespace {

bool is_block_tag(const std::string& name) {
    return name == "br" || name == "/div" || name == "/p" || name == "/td" || name == "/tr" || name == "/li" ||
           name == "/h1" || name == "/h2" || name == "/h3" || name == "/h4" || name == "/h5" || name == "/h6" ||
           name == "/table" || name == "/section" || name == "/article";
}

bool is_space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

// 此处把 html.cpp 的 find_tag_end 改了改搬过来，职责差不多
std::size_t find_tag_end(const std::string& s, std::size_t pos) {
    // 从 pos 往后找 '>'，跳过引号里的内容
    // 跳过引号里内容是因为引号里的可能有 '>'，直接 find 找到的不一定是标签结束的 '>'
    bool in_double_quote = false, in_single_quote = false;
    for (std::size_t i = pos; i < s.size(); i++) {
        char c = s[i];
        if (in_double_quote) {
            if (c == '"') {
                in_double_quote = false;  // 扫到完整的""字符串，此时不在""字符串内
            }
        } else if (in_single_quote) {
            if (c == '\'') {
                in_single_quote = false;  // 扫到完整的''字符串，此时不在''字符串内
            }
        } else {
            switch (c) {
                case '"':
                    in_double_quote = true;  // 进入""字符串，忽略里面所有的字符
                    break;
                case '\'':
                    in_single_quote = true;  // 进入''字符串，忽略里面所有的字符
                    break;
                case '>':
                    return i;
            }
        }
    }
    return std::string::npos;  // 找不到
}

std::string tag_name(const std::string& s, std::size_t begin, std::size_t end) {
    std::size_t i = begin;
    bool closing = false;  // 是闭合标签
    if (i < end && s[i] == '/') {
        closing = true;
        i++;
    }
    std::size_t name_begin = i;
    while (i < end && !is_space(s[i]) && s[i] != '/') {
        i++;
    }
    std::string name = lower_ascii(s.substr(name_begin, i - name_begin));
    return closing ? '/' + name : name;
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
        std::size_t gt_pos = find_tag_end(s, i + 1);  //
        if (gt_pos == std::string::npos) {
            out += '<';  // 不是标签，按普通字符处理
            i++;
            continue;
        }

        std::string name = tag_name(s, i + 1, gt_pos);
        if (name == "script" || name == "style") {  // 找到的是 JS 脚本或样式，直接跳过
            // 找结束标签
            std::size_t close_tag_pos = s.find("</", gt_pos + 1);
            while (close_tag_pos != std::string::npos) {
                std::size_t close_tag_end_pos = find_tag_end(s, close_tag_pos + 1);
                if (close_tag_end_pos == std::string::npos) {
                    close_tag_pos = std::string::npos;
                    break;
                }
                if (tag_name(s, close_tag_pos + 1, close_tag_end_pos) == "/" + name) {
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

}  // namespace text
}  // namespace nc
