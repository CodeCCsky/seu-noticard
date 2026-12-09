
#include "parse/html.h"

#include <cstddef>
#include <string>
#include <vector>

#include "util/text.h"

namespace nc {
namespace parse {

namespace {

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

bool is_space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

std::string find_attr(const std::string& s, std::size_t begin, std::size_t end, const std::string& name) {
    std::size_t i = begin;
    while (i < end) {
        while (i < end && (is_space(s[i]) || s[i] == '/')) {  // 跳过空白
            i++;
        }

        // 获得 name
        std::size_t name_begin = i;
        while (i < end && !is_space(s[i]) && s[i] != '=' && s[i] != '/') {
            i++;
        }
        std::string attr_name = s.substr(name_begin, i - name_begin);

        // 找属性值
        while (i < end && is_space(s[i])) {
            i++;
        }
        if (i >= end || s[i] != '=') {
            continue;  // 跳过没有值的属性，如 disabled、download
            // 测试 fixtures 里正好都没有这种情况，所以第一遍看的时候都没发现这个问题...
        }
        i++;  // 跳过 '='
        while (i < end && is_space(s[i])) {
            i++;
        }
        if (i >= end) {
            break;
        }
        char quote = s[i];
        if (quote != '"' && quote != '\'') {
            while (i < end && !is_space(s[i])) {
                i++;
            }
            continue;  // 抛弃不带引号的值
        }
        i++;  // 跳过开头引号

        // 属性值
        std::size_t value_begin = i;
        while (i < end && s[i] != quote) {
            i++;
        }

        if (text::lower_ascii(attr_name) == name) {
            return s.substr(value_begin, i - value_begin);
        }
        i++;  // 跳过结尾引号
    }
    return std::string();
}

}  // namespace

std::vector<Anchor> find_anchors(const std::string& html) {
    std::vector<Anchor> out;
    std::size_t i = 0;
    while (i < html.size()) {
        std::size_t pos = html.find('<', i);
        if (pos == std::string::npos) {
            break;
        }
        i = pos + 1;                   // 下次至少从 pos + 1 开始找
        if (pos + 2 >= html.size()) {  // 越界检查
            break;
        }
        char name = html[pos + 1];
        if (name != 'a' && name != 'A') {
            continue;
        }
        char next = html[pos + 2];
        if (!is_space(next) && next != '>' && next != '/') {
            continue;  // 排除其他标签，只找 <a>、<a/>或<a href=...>
        }
        std::size_t tag_end_pos = find_tag_end(html, pos + 2);
        if (tag_end_pos == std::string::npos) {
            break;
        }
        i = tag_end_pos + 1;

        std::string href = find_attr(html, pos + 2, tag_end_pos, "href");
        if (href.empty()) {
            continue;  // 跳过空链接
        }

        Anchor a;
        a.pos = pos;
        a.href = href;
        a.title_attr = find_attr(html, pos + 2, tag_end_pos, "title");

        std::size_t close_tag_pos = html.find("</a", tag_end_pos + 1);
        if (close_tag_pos == std::string::npos) {
            close_tag_pos = html.find("</A", tag_end_pos + 1);
        }
        if (close_tag_pos != std::string::npos) {
            std::string inner = html.substr(tag_end_pos + 1, close_tag_pos - tag_end_pos - 1);
            a.text = text::trim(text::strip_tags(inner));
        }

        out.push_back(a);
    }
    return out;
}

}  // namespace parse
}  // namespace nc
