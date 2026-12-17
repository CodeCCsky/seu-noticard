/*
把列表页的 HTML 变成 RawItem 列表
*/

#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "model/types.h"

namespace nc {
namespace parse {

struct ParseResult {
    std::vector<RawItem> items;  // 解析出的条目，失败时为空
    int candidates = 0;          // 过滤前的候选
    std::string strategy;        // 记录这次用的是哪种解析方案 block / anchor-window / none
    std::string error;           // 非空表示失败
};

struct ListHints {
    std::vector<std::string> item_class;  // 条目块 class 提示
    std::vector<std::string> date_class;  // 块内日期 class 提示
    int year_hint = 0;
};

ParseResult parse_list(const std::string& html, const std::string& base_url, const ListHints& hints,
                       const std::string& site, const std::string& channel);

}  // namespace parse
}  // namespace nc

/*

*/
