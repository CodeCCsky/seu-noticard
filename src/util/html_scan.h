/*
HTML 语法扫描工具
*/
/*
本来这部分放在 text 和 html 里的，但是好像不太适配 text 的职责，而且分两个地方放，改的时候很容易忘记
遂拆出来单独做一个头文件
*/

#pragma once

#include <cstddef>
#include <string>

namespace nc {
namespace scan {

bool is_space(char c);

std::size_t find_tag_end(const std::string& s, std::size_t pos);

std::string tag_name(const std::string& s, std::size_t begin, std::size_t end);

}  // namespace scan
}  // namespace nc
