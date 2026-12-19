/*
读 config/*.json ，给爬虫、解析、标签等提供配置信息
*/
#pragma once
#include <cstddef>
#include <string>
#include <vector>
#include <map>

#include "util/status.h"

namespace nc {
namespace config {

struct ChannelConfig {
    std::string key, name, url; // key:栏目，如"jwxx"
    std::vector<std::string> item_class; // 条目块 class 提示
    std::vector<std::string> date_class; // 块内日期 class 提示
    std::vector<std::string> content_class; // 正文区 class 提示
    bool allow_external = false; // 是否保留站外链接
    bool enabled = true; // 是否启用
};

struct SiteConfig {
    std::string key, name, host; // host:域名，如"https://jwc.seu.edu.cn"，不用带末尾斜杠
    std::vector<ChannelConfig> channels; // 栏目列表
};

struct TagRule {
    std::string key, name; // key:八类之一
    std::vector<std::string> keywords; // 关键词列表
};

struct Config {
    int rate_limit_ms = 3000; // 抓取间隔限制，默认为 3000ms (3s)
    int timeout_ms = 20000; // 单次请求超时时长
    int detail_limit = 60; // 每次抓取详情页的最大条目数，超过则只抓前面几条
    int tag_threshold = 2; // 关键词命中阈值，达到或超过后则分类
    std::vector<SiteConfig> sites;
    std::vector<TagRule> tags;
    std::map<std::string, std::vector<std::string>> field_aliases; // 字段别名
};
Status load_config(const std::string& config_dir, Config* out); // 读取 config/*.json 配置文件，返回状态信息
Status create_default_config(const std::string& config_dir); // 创建默认配置文件，覆盖原有文件，返回状态信息

}
}

/*
### load_config 语义
读取 config/*.json 配置文件，返回是否成功，失败则写入 err
注意：load_config 不会自动创建文件！
将会读取三个文件：
- sites.json 站点和栏目
- tags.json 标签和关键词
- fields.json 字段别名
缺文件时使用内置默认值，只有解析失败才会报错。
参数：
- config_dir: 配置文件目录，空串则使用内置默认目录 "./config"
- out: 输出配置对象

### create_default_config 语义
创建默认配置文件，覆盖原有文件
参数：
- config_dir: 配置文件目录，空串则使用内置默认目录 "./config"
*/
