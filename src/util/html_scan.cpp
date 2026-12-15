
#include "util/html_scan.h"

#include <cstddef>
#include <string>

namespace nc {
namespace scan {

namespace {
// 这个是搬的 text，防止循环引入。虽然可以再设计一个 ascii.h 之类的绕过循环引入，但是太麻烦了，而且 lower_ascii
// 逻辑很简单，重写一遍也无妨...
std::string lower_ascii(const std::string& s) {
    std::string out = s;
    for (std::size_t i = 0; i < out.size(); i++) {
        if (out[i] >= 'A' && out[i] <= 'Z') {
            out[i] = static_cast<char>(out[i] - 'A' + 'a');
        }
    }
    return out;
}

}  // namespace

bool is_space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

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
    // 取 [begin,end) 里的 tag 名字（转小写，若以'/'开头，保留前导'/'）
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

}  // namespace scan
}  // namespace nc
