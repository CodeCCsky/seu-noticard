
#include "util/text.h"

#include <algorithm>
#include <cctype>
#include <string>

namespace nc {
namespace text {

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

std::string trim(const std::string& s) {
    // 临时代码
    // 去除首尾空格
    if(s.empty()) {
        return s;
    }
    std::size_t start = 0;
    while(start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        start++;
    }
    std::size_t end = s.size();
    while(end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        end--;
    }
    return s.substr(start, end - start);
}

}  // namespace text
}  // namespace nc
