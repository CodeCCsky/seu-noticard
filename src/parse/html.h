/*
HTML 字符串的扫描与切分
处理在 list
*/
#pragma once
#include <cstddef>
#include <string>
#include <vector>

#include "model/types.h"

namespace nc {
namespace parse {

struct Anchor {
    std::string href;        // 链接地址，需已去 “&amp;”
    std::string text;        // 链接文本，需已过一遍 trim
    std::string title_attr;  // title 属性原值
    std::size_t pos = 0;     // "<a" 在输入中的字节偏移
    std::string window;      // 所在条目块的 HTML。find_anchors 留空时由 parse_list 填充
};

std::vector<Anchor> find_anchors(const std::string& html);

std::string absolutize_url(const std::string& base_url, const std::string& href);
std::string normalize_url(const std::string& url);

struct Block {
    std::string html;     // 原始 HTML
    std::size_t pos = 0;  // html 在输入中的字节偏移
};

std::vector<Block> find_blocks(const std::string& html, const std::vector<std::string>& class_hints);
std::string extract_article(const std::string& html, const std::vector<std::string>& class_hints);

}  // namespace parse
}  // namespace nc

/*
### absolutize_url 语义
把相对链接补成绝对 URL
参数：
- base_url：当前页面的 URL
- href：a 标签的 href 属性值，可能是相对链接，也可能是绝对链接
返回：
- 绝对 URL，或空字符串表示无法补全

#### 暂定规则？
支持： //host/path , /path , path , ?query
去掉： #fragment
href 如果已经是绝对 URL，则直接返回（当然要去 #fragment）

### normalize_url 语义
生成去重用的 item_key
参数：
- url：绝对 URL
返回：
- 归一化的 URL，或空字符串表示无法归一化

#### 暂定规则？
- scheme 和 host 小写
- 去掉 #fragment
- 去掉默认端口 e.g. :80 或 :443
- 路径和 query 不变，不去掉斜杠

注意：https://jwc.seu.edu.cn/abc 和 http://jwc.seu.edu.cn/abc 协议不同（http 和 https），视作不同条目


### find_blocks 语义
按 class 提示切分出重复的条目块
参数：
- html：列表页
- class_hints：如 {"news-list-item"} 、{"news"}，空则表示不切分
返回：
- 按出现顺序排列的切分好的块，没有匹配则返回空vector

#### 暂定规则
- class 按空白切成多个类名，任意一个类名与 hint 完全相等即命中，大小写不敏感
- 按标签元素配平（e.g. div 配 div，li 配 li），嵌套的同名标签也要计数
- 返回块的 html 不要包含外层标签！
- 同名的嵌套块只返回最外层（避免重复）

### extract_article 语义
从详情页切出正文区
参数：
- html：详情页
- class_hints：如 wp_articlecontent
返回：
- 正文区内部的 HTML。找不到就返回空串
*/
