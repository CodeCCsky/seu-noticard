/*
数据模型总表
最好不要改
*/
#pragma once
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace nc {

struct RawItem {          // 列表页解析出来的原始条目数据
    std::string url;      // 绝对 url
    std::string title;    // 标题
    std::string date;     // "YYYY-MM-DD"日期，可能为空
    std::string site;     // "jwc"
    std::string channel;  // "jwxx"
};

struct Card {  // 从详情页抽取出来的卡片数据，允许全为空
    std::string time, place, host, deadline;
    std::vector<std::string> tags;  // 8 类（选课 考试 讲座 竞赛 推免 奖助 培养 其他）中的若干种
    int source = 0;                 // 0 规则, 1 AI
    int confidence = 0;             // 置信度，0-100，抽到几个字段算几分
};

enum class ItemState {  // 这条新闻的状态
    New = 0,            // 新
    Read = 1,           // 已读
    Snoozed = 2,        // 已延迟提醒
    Dismissed = 3,      // 已忽略
};

struct DbItem {  // 数据库一行
    long long id = 0;
    RawItem raw;
    Card card;
    ItemState state = ItemState::New;
    long long remind_at = 0;  // Unix 秒，0 = 无
    int snooze_count = 0;
    std::string first_seen = "", last_seen = "";  // "YYYY-MM-DD"日期
    int changed_count = 0;                        // >0 即官网新闻改过
    std::string summary;                          // 正文前 200 个字符或 AI 总结
    int detail_status = 0;                        // 0 待抓 1 成功 2 失败 3 跳过
    int detail_tries = 0;                         // 失败次数 >=3不再尝试
    long long detail_at = 0;                      // 最近一次抓详情时间， Unix 秒
    bool has_attachment = false;                  // 正文里有附件，如 pdf/doc/xls 等
};

struct ViewItem {  // 传给界面的一条
    DbItem item;
    int days_left = 0;            // 截止剩余天数 （负数代表已过时）
    bool deadline_known = false;  // 是否有截止日期，如果没有就不显示剩余天数
    bool reminder_due = false;    // 是否到提醒时间 到了就置顶+变色
    bool is_new = false;          // 是否是新条目
};

struct ViewModel {                                       // 传给前端界面的数据模型
    std::string rail;                                    // 当前栏目（"all"代表全部）
    std::string tag;                                     // 当前主题
    std::vector<std::pair<std::string, int>> rails;      // 当前站点的栏目+计数
    std::vector<std::pair<std::string, int>> tag_rails;  // 当前主题+计数
    std::vector<ViewItem> items;                         // 当前栏目+主题下的条目
    std::string top_bar_status;                          // 顶部文字
    long long next_crawl_at = 0;                         // 下次抓取时间，Unix 秒
    bool crawling = false;                               // 后台是否正在抓取
    int pending_details_count = 0;                       // 待抓取详情页的条目数
};

}  // namespace nc
