
#include "parse/html.h"

#include <cstddef>
#include <string>
#include <vector>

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
        if (next != ' ' && next != '\t' && next != '\r' && next != '\n' && next != '>' && next != '/') {
            continue;  // 排除其他标签，只找 <a>、<a/>或<a href=...>
        }
        std::size_t tag_end_pos = find_tag_end(html, pos + 2);
        if (tag_end_pos == std::string::npos) {
            break;
        }
        Anchor a;
        a.pos = pos;
        out.push_back(a);
        i = tag_end_pos + 1;
    }
    return out;
}

}  // namespace parse
}  // namespace nc
