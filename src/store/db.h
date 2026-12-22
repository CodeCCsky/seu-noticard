/*
唯一允许写 SQL 的模块，负责处理 SQL 相关逻辑
*/
#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "util/status.h"
#include "model/types.h"

namespace nc {
namespace db {

struct RunRecord {
    std::string started_at, finished_at,  // YYYY-MM-DD HH:MM:SS
        site, channel,                    // 站点、栏目 key
        error;                            // 失败原因，例如 ok=true 时为空
    int pages = 0,                        // 抓了几页
        parsed = 0,                       // 解析出几条
        added = 0;                        // 新增几条
    bool ok = false;                      // 整轮是否成功
};

struct Query {
    std::string rail,       // 栏目过滤，空时等同于"all"
        tag_rail;           // 主题过滤，8 类 key，空时表示不限
    std::string since_ymd;  // 只取 published_at >= 这个日期的条目，空时表示不限
    int limit = 200;
    bool only_unread = false;  // 只取 state=new
};

class Db {
public:
    Db();
    ~Db();
    Db(const Db&) = delete;
    Db& operator=(const Db&) = delete;
    Status open(const std::string& path);
    Status migrate();
    Status upsert(const std::string& item_key, const RawItem& it, const Card& card, bool* added, bool* changed);
    Status query(const Query& q, std::vector<DbItem>* out);
    Status get(long long id, DbItem* out);
    Status set_state(long long id, ItemState st, long long remind_at);
    Status due_reminders(long long now, std::vector<DbItem>* out);
    Status stats(long long now, int* total, int* today_new, int* unread, int* due);
    Status record_run(const RunRecord& record);
    Status channel_ok(const std::string& key, const std::string& watermark);  // watermark 是抓取
    Status channel_fail(const std::string& key, const std::string& error);
    Status pending_details(int limit, std::vector<DbItem>* out);
    Status save_detail(long long id, const std::string& summary, const Card& card, bool has_attachment, int status);
    Status count_pending(int* n);

private:
    struct Impl;
    std::unique_ptr<Impl> p_;
};

}  // namespace db
}  // namespace nc

/*
Db 线程不安全，一个线程一个链接
要先 open 再 migrate

## open
path 文件路径，":memory:" 表示使用内存创建
文件不存在时创建，父目录不存在时用 win32 创建
失败 Error(sqlite3_errmsg(db))

## migrate
建表和索引，可重复执行
全部 CREATE TABLE IF NOT EXISTS 或者 CREATE INDEX IF NOT EXISTS
缺列用 PRAGMA table_info 然后 ALTER TABLE ADD COLUMN


## upsert
列表抓取后写入或更新一条
item_key 去重键，site|channel|归一化url，parse::normalize算好后传入
RawItem 的 url 必须是绝对 url！
card 全空时保留旧值，非空则为覆盖
added、changed 都可为 nullptr

## query
out 不能为空。先清空再填
排序按 published_at DESC, id DESC 降序排
rail 按 site/channel 精确匹配，tag_rail 在逗号分隔的 tag 里做包含匹配

## set_state
改阅读状态，或设置/清除提醒
st==Snoozed时会snooze_count++，其他状态不改。
不会校验 remind_at 是不是在未来时间点！需要手动保证

## due_reminders
取已到点的提醒
now 为 Unix 秒，out 非空。按 remind_at ASC 升序排

## stats
顶栏统计。due 为到点未处理的提醒数。输出可以为 nullptr

## record_run
debug 用

## channel_ok、channel_fail
channel_ok -- last_ok_at=现在，fail_streak=0，watermark=传入值（为空则沿用旧值）
channel_fail -- fail_streak++，last_error=传入值
都会对 channel_state upsert

## pending_details
取待补充详情的条目
条件为 detail_status=0 或 (detail_status=2 AND detail_tries<3)，不会做时间退避，让 crawl 的detail_at 自行过滤

## save_detail
详情抓取结束后回填
status=1或3 时写 summary、卡片字段、has_attachment、tags、source、confidence、detail_status，并把 detail_tries 清零
status=2 时只写 detail_status=2、detail_tries++、detail_at=现在

*/
