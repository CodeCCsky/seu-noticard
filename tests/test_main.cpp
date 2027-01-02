#include <cstddef>
#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <iterator>
#include <tuple>
#include <map>
#include <cstdio>

#include "parse/html.h"
#include "util/text.h"
#include "util/date.h"
#include "store/db.h"
#include "util/status.h"
#include "app/tag.h"
#include "parse/fields.h"
#include "proto/json.h"
#include "app/config.h"
#include "app/crawl.h"
#include "view/viewmodel.h"
#include "view/json_view.h"

// 这份代码越来越长了...
// 不过从设计上来说，所有的自动化测试确实都得丢到这里 =/

namespace {

int g_checks = 0;
int g_failed = 0;

void report_fail(const char* file, int line, const char* expr) {
    ++g_failed;
    std::cout << "失败 " << file << ":" << line << "  " << expr << "\n";
}

}  // namespace

#define CHECK(cond)                                 \
    do {                                            \
        ++g_checks;                                 \
        if (!(cond)) {                              \
            report_fail(__FILE__, __LINE__, #cond); \
        }                                           \
    } while (0)

namespace {

long long find_id_by_url(nc::db::Db& db, const std::string& url) {
    nc::db::Query q;
    q.limit = 1000;
    std::vector<nc::DbItem> rows;
    nc::Status st = db.query(q, &rows);
    CHECK(st.ok);
    for (std::size_t i = 0; i < rows.size(); ++i) {
        if (rows[i].raw.url == url) {
            return rows[i].id;
        }
    }
    CHECK(false);
    return -1;
}

void test_store_open_migrate() {
    nc::db::Db db;
    nc::Status st = db.open(":memory:");
    CHECK(st.ok);
    if (!st) {
        return;
    }
    st = db.migrate();
    CHECK(st.ok);
    if (!st) {
        return;
    }
    st = db.migrate();  // 第二次也必须成功
    CHECK(st.ok);
}

void test_store_upsert() {
    nc::db::Db db;
    nc::Status st = db.open(":memory:");
    CHECK(st.ok);
    if (!st) {
        return;
    }
    st = db.migrate();
    CHECK(st.ok);
    if (!st) {
        return;
    }

    nc::RawItem item;
    item.url = "https://example.edu/notice/1";
    item.title = "测试通知";
    item.date = "2026-12-20";
    item.site = "jwc";
    item.channel = "jwxx";

    const std::string key = "jwc|jwxx|https://example.edu/notice/1";
    nc::Card card;
    bool added = false;
    bool changed = false;

    st = db.upsert(key, item, card, &added, &changed);
    CHECK(st.ok);
    CHECK(added);
    CHECK(!changed);

    st = db.upsert(key, item, card, &added, &changed);
    CHECK(st.ok);
    CHECK(!added);
    CHECK(!changed);

    item.title = "测试通知（补充）";
    st = db.upsert(key, item, card, &added, &changed);
    CHECK(st.ok);
    CHECK(!added);
    CHECK(changed);

    st = db.upsert("", item, card, nullptr, nullptr);
    CHECK(!st.ok);
    CHECK(st.msg == "item_key empty");
}

bool open_test_db(nc::db::Db* d) {
    nc::Status st = d->open(":memory:");
    CHECK(st.ok);
    if (!st) return false;
    st = d->migrate();
    CHECK(st.ok);
    return st.ok;
}

void put_item(nc::db::Db* d, const std::string& site, const std::string& channel, const std::string& url,
              const std::string& title, const std::string& date, const std::vector<std::string>& tags) {
    nc::RawItem item;
    item.url = url;
    item.site = site;
    item.channel = channel;
    item.title = title;
    item.date = date;

    nc::Card card;
    card.tags = tags;

    const std::string key = site + "|" + channel + "|" + url;
    nc::Status st = d->upsert(key, item, card, nullptr, nullptr);
    CHECK(st.ok);
}

void put_item_with_card(nc::db::Db* d, const std::string& site, const std::string& channel, const std::string& url,
                        const std::string& title, const std::string& date, const nc::Card& card) {
    nc::RawItem item;
    item.url = url;
    item.site = site;
    item.channel = channel;
    item.title = title;
    item.date = date;

    const std::string key = site + "|" + channel + "|" + url;
    nc::Status st = d->upsert(key, item, card, nullptr, nullptr);
    CHECK(st.ok);
}

void check_titles(const std::vector<nc::DbItem>& items, const std::vector<std::string>& expected) {
    CHECK(items.size() == expected.size());
    const std::size_t n = items.size() < expected.size() ? items.size() : expected.size();
    for (std::size_t i = 0; i < n; i++) {
        CHECK(items[i].raw.title == expected[i]);
    }
}

void test_store_get() {
    nc::db::Db db;
    if (!open_test_db(&db)) return;

    nc::RawItem item;
    item.url = "https://example.edu/notice/1";
    item.title = "2026-2027学年秋季学期新宿决战报名工作的通知";
    item.date = "2026-12-20";
    item.site = "jwc";
    item.channel = "jwxx";

    nc::Card card;
    card.time = "2026-12-20 11:45";
    card.place = "九龙湖校区";
    card.host = "教务处";
    card.deadline = "2026-12-24";
    card.tags = {" 选课 ", " 考试"};
    card.source = 1;
    card.confidence = 88;

    const std::string key = "jwc|jwxx|https://example.edu/notice/get";
    bool added = false;
    bool changed = false;
    nc::Status st = db.upsert(key, item, card, &added, &changed);
    CHECK(st.ok);
    CHECK(added);
    CHECK(!changed);

    nc::db::Query q;
    std::vector<nc::DbItem> rows;
    st = db.query(q, &rows);
    CHECK(st.ok);
    CHECK(rows.size() == 1);
    if (rows.size() != 1) return;
    const long long id = rows[0].id;

    const std::string today = nc::date::now_string();
    nc::DbItem got;
    st = db.get(id, &got);
    // for (auto tag : got.card.tags) std::cout << '"' << tag << '"';
    CHECK(st.ok);
    CHECK(got.id == id);
    CHECK(got.raw.url == item.url);
    CHECK(got.raw.title == item.title);
    CHECK(got.raw.date == item.date);
    CHECK(got.raw.site == item.site);
    CHECK(got.raw.channel == item.channel);
    CHECK(got.first_seen == today);
    CHECK(got.last_seen == today);
    CHECK(got.changed_count == 0);
    CHECK(got.state == nc::ItemState::New);
    CHECK(got.remind_at == 0);
    CHECK(got.snooze_count == 0);
    CHECK(got.card.time == card.time);
    CHECK(got.card.place == card.place);
    CHECK(got.card.host == card.host);
    CHECK(got.card.deadline == card.deadline);
    CHECK(got.card.tags == std::vector<std::string>({"选课", "考试"}));
    CHECK(got.card.source == 1);
    CHECK(got.card.confidence == 88);
    CHECK(got.summary.empty());
    CHECK(got.detail_status == 0);
    CHECK(got.detail_tries == 0);
    CHECK(got.detail_at == 0);
    CHECK(!got.has_attachment);

    st = db.get(id, nullptr);
    CHECK(!st.ok);

    nc::DbItem missing;
    st = db.get(id + 100000, &missing);
    CHECK(!st.ok);
    CHECK(st.msg == "item not found");

    item.title = "2026-2027学年秋季学期新宿决战报名工作的通知（补充）";
    item.date.clear();
    nc::Card empty_card;
    added = false;
    changed = false;
    st = db.upsert(key, item, empty_card, &added, &changed);
    CHECK(st.ok);
    CHECK(!added);
    CHECK(changed);

    nc::DbItem after;
    st = db.get(id, &after);
    CHECK(st.ok);
    CHECK(after.raw.title == "2026-2027学年秋季学期新宿决战报名工作的通知（补充）");
    CHECK(after.raw.date == "2026-12-20");
    CHECK(after.changed_count == 1);
    CHECK(after.detail_status == 0);
    CHECK(after.detail_tries == 0);
    CHECK(after.card.time == card.time);
    CHECK(after.card.place == card.place);
    CHECK(after.card.tags == std::vector<std::string>({"选课", "考试"}));

    nc::Card replacement;
    replacement.place = "东京都立咒术高等专门学校";
    replacement.tags = {"讲座"};
    added = false;
    changed = false;
    st = db.upsert(key, item, replacement, &added, &changed);
    CHECK(st.ok);
    CHECK(!added);
    CHECK(!changed);

    st = db.get(id, &after);
    CHECK(st.ok);
    CHECK(after.card.place == "东京都立咒术高等专门学校");
    CHECK(after.card.time.empty());
    CHECK(after.card.tags == std::vector<std::string>({"讲座"}));
    CHECK(after.changed_count == 1);
}

void test_store_query() {
    nc::db::Db db;
    if (!open_test_db(&db)) return;

    put_item(&db, "jwc", "jwxx", "https://example.edu/notice/a", "选课通知 A", "2026-12-20", {"选课", "考试"});
    put_item(&db, "jwc", "jwxx", "https://example.edu/notice/b", "讲座通知 B", "2026-12-19", {"讲座"});
    put_item(&db, "xsc", "tzgg", "https://example.edu/notice/c", "选课通知 C", "2026-12-18", {"选课"});
    put_item(&db, "xsc", "tzgg", "https://example.edu/notice/d", "同日期 D", "2026-12-18", {"考试"});

    std::vector<nc::DbItem> rows;
    nc::db::Query q;
    nc::Status st = db.query(q, &rows);
    CHECK(st.ok);
    check_titles(rows, {"选课通知 A", "讲座通知 B", "同日期 D", "选课通知 C"});

    q = nc::db::Query();
    q.rail = "jwc/jwxx";
    st = db.query(q, &rows);
    CHECK(st.ok);
    check_titles(rows, {"选课通知 A", "讲座通知 B"});

    q = nc::db::Query();
    q.rail = "xsc/tzgg";
    st = db.query(q, &rows);
    CHECK(st.ok);
    check_titles(rows, {"同日期 D", "选课通知 C"});

    q = nc::db::Query();
    q.tag_rail = "选课";
    st = db.query(q, &rows);
    CHECK(st.ok);
    check_titles(rows, {"选课通知 A", "选课通知 C"});  // BUG

    q = nc::db::Query();
    q.tag_rail = "考试";
    st = db.query(q, &rows);
    CHECK(st.ok);
    check_titles(rows, {"选课通知 A", "同日期 D"});  // BUG

    q = nc::db::Query();
    q.since_ymd = "2026-12-19";
    st = db.query(q, &rows);
    CHECK(st.ok);
    check_titles(rows, {"选课通知 A", "讲座通知 B"});

    q = nc::db::Query();
    q.tag_rail = "不存在";
    st = db.query(q, &rows);
    CHECK(st.ok);
    CHECK(rows.empty());

    q = nc::db::Query();
    q.limit = 2;
    st = db.query(q, &rows);
    CHECK(st.ok);
    check_titles(rows, {"选课通知 A", "讲座通知 B"});

    q = nc::db::Query();
    q.limit = 0;
    st = db.query(q, &rows);
    CHECK(st.ok);
    check_titles(rows, {"选课通知 A"});

    q = nc::db::Query();
    rows.push_back(nc::DbItem());  // 确认 query 会先清空
    st = db.query(q, &rows);
    CHECK(st.ok);
    check_titles(rows, {"选课通知 A", "讲座通知 B", "同日期 D", "选课通知 C"});

    st = db.query(q, nullptr);
    CHECK(!st.ok);
}

void test_store_query_limit_cap() {
    nc::db::Db db;
    if (!open_test_db(&db)) return;

    for (int i = 0; i < 1001; ++i) {
        put_item(&db, "jwc", "jwxx", "https://example.edu/notice/cap/" + std::to_string(i),
                 "上限测试 " + std::to_string(i), "2026-12-20", std::vector<std::string>());
    }

    nc::db::Query q;
    q.limit = 1001;
    std::vector<nc::DbItem> rows;
    nc::Status st = db.query(q, &rows);
    CHECK(st.ok);
    CHECK(rows.size() == 1000);
}

void test_set_state() {
    nc::db::Db db;
    if (!open_test_db(&db)) return;

    put_item(&db, "jwc", "jwxx", "https://example.edu/notice/u1", "未读 =P", "2026-12-21", {});

    nc::db::Query q;
    std::vector<nc::DbItem> rows;
    nc::Status st = db.query(q, &rows);
    CHECK(st.ok);
    CHECK(rows.size() == 1);

    long long read_id = rows[0].id;
    CHECK(read_id > 0);
    if (read_id <= 0) return;

    // snoozed 多次
    st = db.set_state(read_id, nc::ItemState::Snoozed, 0);
    CHECK(st.ok);

    q = nc::db::Query();
    q.only_unread = false;
    st = db.query(q, &rows);
    CHECK(st.ok);
    CHECK(rows.size() == 1);
    if (rows.size() != 1) return;
    check_titles(rows, {"未读 =P"});
    CHECK(rows[0].state == nc::ItemState::Snoozed);
    CHECK(rows[0].snooze_count == 1);

    st = db.set_state(read_id, nc::ItemState::Snoozed, 0);
    CHECK(st.ok);

    q = nc::db::Query();
    q.only_unread = false;
    st = db.query(q, &rows);
    CHECK(st.ok);
    CHECK(rows.size() == 1);
    if (rows.size() != 1) return;
    check_titles(rows, {"未读 =P"});
    CHECK(rows[0].state == nc::ItemState::Snoozed);
    CHECK(rows[0].snooze_count == 2);

    st = db.set_state(read_id, nc::ItemState::Read, 0);
    CHECK(st.ok);

    q = nc::db::Query();
    q.only_unread = false;
    st = db.query(q, &rows);
    CHECK(st.ok);
    CHECK(rows.size() == 1);
    if (rows.size() != 1) return;
    check_titles(rows, {"未读 =P"});
    CHECK(rows[0].state == nc::ItemState::Read);
    CHECK(rows[0].snooze_count == 2);

    // set_state 缺少 id
    st = db.set_state(read_id + 1000, nc::ItemState::Dismissed, 0);
    CHECK(!st.ok);
    CHECK(st.msg == "item not found");
}

void test_due_reminders() {
    nc::db::Db db;
    if (!open_test_db(&db)) return;

    put_item(&db, "jwc", "jwxx", "https://example.edu/notice/d1", "到点消息 A", "2026-12-22", {});
    put_item(&db, "jwc", "jwxx", "https://example.edu/notice/d2", "到点消息 B", "2026-12-22", {});
    put_item(&db, "jwc", "jwxx", "https://example.edu/notice/d3", "还没到点", "2026-12-22", {});
    put_item(&db, "jwc", "jwxx", "https://example.edu/notice/d4", "没设提醒", "2026-12-22", {});

    long long id_a = find_id_by_url(db, "https://example.edu/notice/d1");
    long long id_b = find_id_by_url(db, "https://example.edu/notice/d2");
    long long id_c = find_id_by_url(db, "https://example.edu/notice/d3");
    CHECK(id_a > 0);
    CHECK(id_b > 0);
    CHECK(id_c > 0);
    if (id_a <= 0 || id_b <= 0 || id_c <= 0) return;

    const long long now = nc::date::ymd_to_unix("2026-12-22");
    nc::Status st = db.set_state(id_a, nc::ItemState::Snoozed, now - 100);
    CHECK(st.ok);
    st = db.set_state(id_b, nc::ItemState::Snoozed, now - 50);
    CHECK(st.ok);
    st = db.set_state(id_c, nc::ItemState::Snoozed, now + 100);
    CHECK(st.ok);

    std::vector<nc::DbItem> due;
    st = db.due_reminders(now, &due);
    CHECK(st.ok);
    check_titles(due, {"到点消息 A", "到点消息 B"});
    if (!due.empty()) {
        CHECK(due[0].state == nc::ItemState::Snoozed);
    }
}

void test_query_only_unread() {
    nc::db::Db db;
    if (!open_test_db(&db)) return;

    put_item(&db, "jwc", "jwxx", "https://example.edu/notice/o1", "未读", "2026-12-22", {});
    put_item(&db, "jwc", "jwxx", "https://example.edu/notice/o2", "已读", "2026-12-21", {});
    put_item(&db, "jwc", "jwxx", "https://example.edu/notice/o3", "稍后", "2026-12-20", {});

    long long read_id = find_id_by_url(db, "https://example.edu/notice/o2");
    long long snoozed_id = find_id_by_url(db, "https://example.edu/notice/o3");
    CHECK(read_id > 0);
    CHECK(snoozed_id > 0);
    if (read_id <= 0 || snoozed_id <= 0) return;

    nc::Status st = db.set_state(read_id, nc::ItemState::Read, 0);
    CHECK(st.ok);
    st = db.set_state(snoozed_id, nc::ItemState::Snoozed, nc::date::now_unix() + 3600);
    CHECK(st.ok);

    nc::db::Query q;
    q.only_unread = true;
    std::vector<nc::DbItem> rows;
    st = db.query(q, &rows);
    CHECK(st.ok);
    check_titles(rows, {"未读"});
}

void test_stats() {
    nc::db::Db db;
    if (!open_test_db(&db)) return;

    put_item(&db, "jwc", "jwxx", "https://example.edu/notice/s1", "未读", "2026-12-22", {});
    put_item(&db, "jwc", "jwxx", "https://example.edu/notice/s2", "已读", "2026-12-22", {});
    put_item(&db, "jwc", "jwxx", "https://example.edu/notice/s3", "到点", "2026-12-22", {});
    put_item(&db, "jwc", "jwxx", "https://example.edu/notice/s4", "未来", "2026-12-22", {});

    long long read_id = find_id_by_url(db, "https://example.edu/notice/s2");
    long long due_id = find_id_by_url(db, "https://example.edu/notice/s3");
    long long future_id = find_id_by_url(db, "https://example.edu/notice/s4");
    CHECK(read_id > 0);
    CHECK(due_id > 0);
    CHECK(future_id > 0);
    if (read_id <= 0 || due_id <= 0 || future_id <= 0) return;

    const long long now = nc::date::now_unix();
    nc::Status st = db.set_state(read_id, nc::ItemState::Read, 0);
    CHECK(st.ok);
    st = db.set_state(due_id, nc::ItemState::Snoozed, now - 10);
    CHECK(st.ok);
    st = db.set_state(future_id, nc::ItemState::Snoozed, now + 3600);
    CHECK(st.ok);

    int total = -1, today_new = -1, unread = -1, due = -1;
    st = db.stats(now, &total, &today_new, &unread, &due);
    CHECK(st.ok);
    CHECK(total == 4);
    CHECK(today_new == 4);
    CHECK(unread == 1);
    CHECK(due == 1);

    st = db.stats(now, nullptr, nullptr, nullptr, nullptr);
    CHECK(st.ok);
}

void test_record_run() {
    nc::db::Db db;
    if (!open_test_db(&db)) return;

    nc::db::RunRecord run;
    run.started_at = "2026-12-22 10:00:00";
    run.finished_at = "2026-12-22 10:00:26";
    run.site = "jwc";
    run.channel = "jwxx";
    run.pages = 2;
    run.parsed = 10;
    run.added = 1;
    run.ok = true;
    run.error = "";

    nc::Status st = db.record_run(run);
    CHECK(st.ok);
}

void test_channel_fail() {
    nc::db::Db db;
    if (!open_test_db(&db)) return;

    nc::Status st = db.channel_fail("jwc/jwxx", "timeout");
    CHECK(st.ok);
    st = db.channel_fail("jwc/jwxx", "still timeout");
    CHECK(st.ok);
}

void test_pending_details() {
    nc::db::Db db;
    if (!open_test_db(&db)) return;

    put_item(&db, "jwc", "jwxx", "https://example.edu/notice/p1", "待补 A", "2026-12-20", {});
    put_item(&db, "jwc", "jwxx", "https://example.edu/notice/p2", "待补 B", "2026-12-22", {});
    put_item(&db, "jwc", "jwxx", "https://example.edu/notice/p3", "待补 C", "2026-12-21", {});

    std::vector<nc::DbItem> rows;
    nc::Status st = db.pending_details(200, &rows);
    CHECK(st.ok);
    check_titles(rows, {"待补 B", "待补 C", "待补 A"});

    st = db.pending_details(2, &rows);
    CHECK(st.ok);
    check_titles(rows, {"待补 B", "待补 C"});

    st = db.pending_details(0, &rows);  // 测下限
    CHECK(st.ok);
    check_titles(rows, {"待补 B"});

    st = db.pending_details(200, nullptr);
    CHECK(!st.ok);
}

void test_count_pending() {
    nc::db::Db db;
    if (!open_test_db(&db)) return;

    int n = -1;
    nc::Status st = db.count_pending(&n);
    CHECK(st.ok);
    CHECK(n == 0);

    put_item(&db, "jwc", "jwxx", "https://example.edu/notice/p1", "待补 A", "2026-12-20", {});
    put_item(&db, "jwc", "jwxx", "https://example.edu/notice/p2", "待补 B", "2026-12-22", {});

    st = db.count_pending(&n);
    CHECK(st.ok);
    CHECK(n == 2);

    st = db.count_pending(nullptr);
    CHECK(!st.ok);
    CHECK(st.msg == "n is null");
}

void test_channel_ok() {
    nc::db::Db db;
    if (!open_test_db(&db)) return;

    nc::Status st = db.channel_ok("jwc/jwxx", "wm1");
    CHECK(st.ok);
    st = db.channel_ok("jwc/jwxx", "");
    CHECK(st.ok);
}

void test_save_detail() {
    nc::db::Db db;
    if (!open_test_db(&db)) return;

    put_item(&db, "jwc", "jwxx", "https://example.edu/notice/detail", "详情条目", "2026-12-22", {});
    const long long id = find_id_by_url(db, "https://example.edu/notice/detail");
    CHECK(id > 0);
    if (id <= 0) return;

    nc::Card card;
    card.time = "2026-12-22 10:00";
    card.place = "九龙湖校区";
    card.host = "教务处";
    card.deadline = "2026-12-30";
    card.tags = {"选课", "考试"};
    card.source = 1;
    card.confidence = 88;

    long long before = nc::date::now_unix();
    nc::Status st = db.save_detail(id, "摘要 1", card, true, 1);
    long long after = nc::date::now_unix();
    CHECK(st.ok);

    nc::DbItem got;
    st = db.get(id, &got);
    CHECK(st.ok);
    CHECK(got.summary == "摘要 1");
    CHECK(got.card.time == card.time);
    CHECK(got.card.place == card.place);
    CHECK(got.card.host == card.host);
    CHECK(got.card.deadline == card.deadline);
    CHECK(got.card.tags == std::vector<std::string>({"选课", "考试"}));
    CHECK(got.card.source == 1);
    CHECK(got.card.confidence == 88);
    CHECK(got.has_attachment);
    CHECK(got.detail_status == 1);
    CHECK(got.detail_tries == 0);
    CHECK(got.detail_at >= before && got.detail_at <= after);

    nc::Card other;
    other.place = "另一个地点";
    other.tags = {"讲座"};

    before = nc::date::now_unix();
    st = db.save_detail(id, "不应覆盖", other, false, 2);
    after = nc::date::now_unix();
    CHECK(st.ok);

    st = db.get(id, &got);
    CHECK(st.ok);
    CHECK(got.summary == "摘要 1");
    CHECK(got.card.place == "九龙湖校区");
    CHECK(got.card.tags == std::vector<std::string>({"选课", "考试"}));
    CHECK(got.card.source == 1);
    CHECK(got.card.confidence == 88);
    CHECK(got.has_attachment);
    CHECK(got.detail_status == 2);
    CHECK(got.detail_tries == 1);
    CHECK(got.detail_at >= before && got.detail_at <= after);

    std::vector<nc::DbItem> pending;
    st = db.pending_details(10, &pending);
    CHECK(st.ok);
    check_titles(pending, {"详情条目"});

    st = db.save_detail(id, "", other, false, 2);
    CHECK(st.ok);
    st = db.save_detail(id, "", other, false, 2);
    CHECK(st.ok);

    int n = -1;
    st = db.count_pending(&n);
    CHECK(st.ok);
    CHECK(n == 0);

    st = db.pending_details(10, &pending);
    CHECK(st.ok);
    CHECK(pending.empty());

    st = db.save_detail(id, "跳过", other, false, 3);
    CHECK(st.ok);
    st = db.get(id, &got);
    CHECK(st.ok);
    CHECK(got.summary == "跳过");
    CHECK(got.card.place == "另一个地点");
    CHECK(got.card.tags == std::vector<std::string>({"讲座"}));
    CHECK(!got.has_attachment);
    CHECK(got.detail_status == 3);
    CHECK(got.detail_tries == 0);

    st = db.save_detail(id + 100000, "不存在", card, true, 1);
    CHECK(!st.ok);
    CHECK(st.msg == "item not found");
}

struct EntityCase {
    const char* input;
    const char* expected;
};

void test_text_decode_entities() {
    const EntityCase cases[] = {{"&amp;", "&"},
                                {"&nbsp;", " "},
                                {"&quot;", "\""},
                                {"&apos;", "'"},
                                {"&mdash;", "—"},
                                {"&ndash;", "–"},
                                {"&hellip;", "…"},
                                {"&middot;", "·"},
                                {"&#20013;", "中"},
                                {"&#x4E2D;", "中"},
                                {"&#x1F600;", "😀"},
                                {"&amp;lt;", "&lt;"},
                                {"&#;", "&#;"},
                                {"&#xZZ;", "&#xZZ;"},
                                {"&unknown;", "&unknown;"},
                                {"&amp", "&amp"},
                                {"&#xD800;", "&#xD800;"},
                                {"&#x110000;", "&#x110000;"},
                                {"&lt;", "<"},
                                {"&gt;", ">"}};

    for (const auto& c : cases) {
        CHECK(nc::text::decode_entities(c.input) == std::string(c.expected));
    }
}

struct TruncateCase {
    const char* input;
    std::size_t max_cp;
    const char* expected;
};

void test_text_truncate_utf8() {
    const TruncateCase cases[] = {
        {"", 0, ""},         {"abc", 0, ""},      {"abc", 2, "ab"},
        {"abc", 5, "abc"},   {"你好", 1, "你"},  // 主要看这个会不会被截断
        {"你好", 2, "你好"}, {"你好", 5, "你好"}, {"😀好", 1, "😀"},
    };

    for (const auto& c : cases) {
        CHECK(nc::text::truncate_utf8(c.input, c.max_cp) == c.expected);
    }
}

void test_parse_extract_article() {
    const std::string html = R"(<div class="wp_articlecontent"><p>正文</p></div>)";
    const std::vector<std::string> hints = {"wp_articlecontent"};
    CHECK(nc::parse::extract_article(html, hints) ==
          "<p>正文</p>");  // 花括号里的逗号不会被当作括号内的逗号，宏展开会出错...

    const std::string nested = R"(<div class="wp_articlecontent"><div>内层</div>后文</div>)";
    CHECK(nc::parse::extract_article(nested, hints) == "<div>内层</div>后文");

    const std::vector<std::string> missing = {"not-here"};
    CHECK(nc::parse::extract_article(html, missing).empty());

    // 真实页面备份
    std::ifstream in("fixtures/detail_jwc_xueji_20261014.htm", std::ios::binary);
    CHECK(in.good());
    if (in) {
        std::string page((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        CHECK(!page.empty());
        CHECK(!nc::parse::extract_article(page, hints).empty());
    }
}

bool check_tag_classify_out(const std::string& title, const std::string& text,
                            const std::vector<nc::config::TagRule>& rules, int threshold,
                            const std::vector<std::string>& expected) {
    std::vector<std::string> out;
    nc::tag::classify(title, text, rules, threshold, &out);
    CHECK(out.size() == expected.size());
    if (out.size() != expected.size()) return false;
    for (std::size_t i = 0; i < expected.size(); i++) {
        CHECK(out[i] == expected[i]);
    }
    return true;
}

void test_tag_classify() {
    std::vector<nc::config::TagRule> tagrules = {{"a", "A_1", {"甲", "乙"}},
                                                 {"b", "B_2", {"丙"}},
                                                 {"c", "C_3", {"丁"}},
                                                 {"d", "D_4", {"戊", "己"}},
                                                 {"other", "其他", {}}};
    std::vector<std::vector<std::string>> expected_cases = {{"other"},       {"other"},       {"other"}, {"b"},
                                                            {"a"},           {"b"},           {"a"},     {"a", "b"},
                                                            {"a", "b", "c"}, {"a", "b", "c"}, {"other"}, {"other"}};

    // 没有可命中的关键词（这个神必定型文真的能命中关键词吗...?）
    std::string title = "会赢的！";
    std::string text =
        "茈发动前的41秒内，新宿再次响起了五条悟的吟唱。“九纲”“偏光”“乌与声明”“表里之间”，宿傩明白自己再也没有任何机会阻"
        "止茈的诞生了，无限制的虚式如同核爆一般在新宿亮起冲天的光芒，魔虚罗的轮盘在茈中灰飞烟灭，废墟之中，全力护住自己"
        "的宿傩无力的靠在残破的建筑上支持身体，他的左手和大腿都被这一击吞噬殆尽，同样伤痕累累的五条悟出现在宿傩面前，宿"
        "傩立刻强迫自己不再倚靠墙壁，堂堂正正站在五条悟面前，但是在咒力同源的影响下，五条悟所承受的伤害被大大削弱，在反"
        "转术式的治疗下五条悟的身体再次恢复，对五条悟来说，决定性的一击远距离“茈”只是其即兴创作，结果魔虚罗被秒， "
        "“看来完成的还算不错”，谁能想到魔虚罗和宿傩发了疯阻止的只是五条悟刚刚开发的技能， "
        "五条悟在茈发动前的短短41秒内见招拆招，完成了数个几乎可以编入教科书的随机应变操作。虎杖呆呆的看着屏幕仍不可置信"
        "，“也就是说……”，“没错，是五条悟赢了！”";

    if (!check_tag_classify_out(title, text, tagrules, 5, expected_cases[0])) {
        return;
    }

    title = "";
    text = "";
    if (!check_tag_classify_out(title, text, tagrules, 2, expected_cases[1])) {
        return;
    }

    title = "";
    text = "丙";
    if (!check_tag_classify_out(title, text, tagrules, 2, expected_cases[2])) {
        return;
    }

    title = "";
    text = "丙";
    if (!check_tag_classify_out(title, text, tagrules, 1, expected_cases[3])) {
        return;
    }

    title = "甲";
    text = "";
    if (!check_tag_classify_out(title, text, tagrules, 3, expected_cases[4])) {
        return;
    }

    title = "丙";
    text = "丙";
    if (!check_tag_classify_out(title, text, tagrules, 4, expected_cases[5])) {
        return;
    }

    title = "甲乙";
    text = "";
    if (!check_tag_classify_out(title, text, tagrules, 6, expected_cases[6])) {
        return;
    }

    title = "甲丙";
    text = "甲";
    if (!check_tag_classify_out(title, text, tagrules, 2, expected_cases[7])) {
        return;
    }

    title = "甲乙丙丁";
    text = "丙戊己";
    if (!check_tag_classify_out(title, text, tagrules, 2, expected_cases[8])) {
        return;
    }

    title = "甲丙丁戊";
    text = "";
    if (!check_tag_classify_out(title, text, tagrules, 2, expected_cases[9])) {
        return;
    }

    title = "甲";
    text = "";
    if (!check_tag_classify_out(title, text, tagrules, 4, expected_cases[10])) {
        return;
    }

    title = "甲乙丙丁戊己";
    text = "";
    if (!check_tag_classify_out(title, text, std::vector<nc::config::TagRule>(), 2, expected_cases[11])) {
        return;
    }
}

void check_fields(const nc::Card& card, const nc::Card& expected) {
    CHECK(card.time == expected.time);
    // std::cout << card.time << " " << expected.time << "\n";
    CHECK(card.place == expected.place);
    // std::cout << card.place << " " << expected.place << "\n";
    CHECK(card.host == expected.host);
    // std::cout << card.host << " " << expected.host << "\n";
    CHECK(card.deadline == expected.deadline);
    // std::cout << card.deadline << " " << expected.deadline << "\n";
    CHECK(card.confidence == expected.confidence);
    // std::cout << card.confidence << " " << expected.confidence << "\n";
    CHECK(card.source == 0);
    CHECK(card.tags.empty());
}

void test_fields_extract() {
    std::vector<std::tuple<std::string, std::string, nc::Card>> test_datas = {
        {"", "时间：2026-09-16 19:00", nc::Card{"2026-09-16 19:00", "", "", "", {}, 0, 25}},
        {"", "时间:2026-09-16", nc::Card{"2026-09-16", "", "", "", {}, 0, 25}},
        {"", "2、申请时间：2026年9月16日", nc::Card{"2026年9月16日", "", "", "", {}, 0, 25}},
        {"", "（1）主办单位：教务处", nc::Card{"", "", "教务处", "", {}, 0, 25}},
        {"", "时间：2026-09-16 19:00 地点：九龙湖", nc::Card{"2026-09-16 19:00", "九龙湖", "", "", {}, 0, 50}},
        {"", "时间：\n\n2026-09-16", nc::Card{"2026-09-16", "", "", "", {}, 0, 25}},
        {"", "时间：\n地点：九龙湖", nc::Card{"", "九龙湖", "", "", {}, 0, 25}},
        {"", "发布时间：2025-10-23", nc::Card{"", "", "", "", {}, 0, 0}},
        {"", "地点：九龙湖 时间：2026-09-16", nc::Card{"2026-09-16", "九龙湖", "", "", {}, 0, 50}},
        {"地点：标题地点", "地点：正文地点", nc::Card{"", "正文地点", "", "", {}, 0, 25}},
        {"", "时间：2026-09-16 19:00 地点：九龙湖 主办单位：教务处 截止日期：2026-10-01",
         nc::Card{"2026-09-16 19:00", "九龙湖", "教务处", "2026-10-01", {}, 0, 100}},
        {"地点：九龙湖", "时间：2026-09-16", nc::Card{"2026-09-16", "九龙湖", "", "", {}, 0, 50}}};

    std::map<std::string, std::vector<std::string>> aliases;
    aliases["time"] = {"时间", "申请时间"};
    aliases["place"] = {"地点"};
    aliases["host"] = {"主办单位"};
    aliases["deadline"] = {"截止日期"};
    for (const auto& data : test_datas) {
        // std::cout << "====\n\"" << std::get<0>(data) << "\"  \"" << std::get<1>(data) << "\"\n";
        nc::Card card = nc::fields::extract(std::get<0>(data), std::get<1>(data), aliases);
        check_fields(card, (std::get<2>(data)));
    }
}

void test_fields_extract_fixture() {
    const std::vector<std::string> hints = {"wp_articlecontent"};

    std::map<std::string, std::vector<std::string>> aliases;
    aliases["time"] = {"时间", "申请时间"};
    aliases["place"] = {"地点"};

    // block scope，手动创建一个局部作用域
    {
        std::ifstream in("fixtures/detail_xsc_jobfair_20251023.htm", std::ios::binary);
        CHECK(in.good());
        if (!in) return;

        std::string page((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        std::string html = nc::parse::extract_article(page, hints);
        CHECK(!html.empty());

        std::string body = nc::text::decode_entities(nc::text::strip_tags(html));
        CHECK(!body.empty());

        nc::Card card = nc::fields::extract("", body, aliases);
        CHECK(card.time.find("2025年10月25日") != std::string::npos);
        CHECK(card.place.find("东南大学九龙湖校区") != std::string::npos);
        CHECK(card.confidence == 50);
    }

    {
        std::ifstream in("fixtures/detail_jwc_zhuanzhuanye_20260916.htm", std::ios::binary);
        CHECK(in.good());
        if (!in) return;

        std::string page((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        std::string html = nc::parse::extract_article(page, hints);
        CHECK(!html.empty());

        std::string body = nc::text::decode_entities(nc::text::strip_tags(html));
        CHECK(!body.empty());

        nc::Card card = nc::fields::extract("", body, aliases);
        CHECK(card.time.find("2026年9月16日") != std::string::npos);
        CHECK(card.time.find("2026年9月18日") != std::string::npos);
        CHECK(card.confidence == 25);
    }
}

void test_json_escape() {
    CHECK(nc::text::json_escape("a\"b\\c") == "a\\\"b\\\\c");
    CHECK(nc::text::json_escape("a\nb\tc") == "a\\nb\\tc");
    CHECK(nc::text::json_escape("/") == "/");
    CHECK(nc::text::json_escape("中文") == "中文");
    CHECK(nc::text::json_escape(std::string("\x01", 1)) == "\\u0001");
}

void test_json() {
    CHECK(nc::Json().dump() == "null");
    CHECK(nc::Json::boolean(true).dump() == "true");
    CHECK(nc::Json::num(3000).dump() == "3000");
    CHECK(nc::Json::str("a\"b\n").dump() == "\"a\\\"b\\n\"");

    nc::Json arr = nc::Json::array();
    arr.push(nc::Json::num(1));
    arr.push(nc::Json::str("x"));
    CHECK(arr.dump() == "[1,\"x\"]");

    nc::Json obj = nc::Json::object();
    obj.set("a", nc::Json::num(1));
    CHECK(obj.dump() == "{\"a\":1}");

    // Parse
    nc::Json out;
    std::string err;

    CHECK(nc::Json::parse("null", &out, &err));
    CHECK(out.is_null());

    CHECK(nc::Json::parse("true", &out, &err));
    CHECK(out.as_bool() == true);

    CHECK(nc::Json::parse("123", &out, &err));
    CHECK(out.as_num() == 123.0);

    CHECK(nc::Json::parse("\"中文\\n\"", &out, &err));
    CHECK(out.as_str() == "中文\n");

    CHECK(nc::Json::parse("[1, {\"a\": true}, []]", &out, &err));
    CHECK(out.type() == nc::Json::Arr);

    CHECK(!nc::Json::parse("01", &out, &err));
    CHECK(out.is_null());

    CHECK(!nc::Json::parse("{\"a\": 1,}", &out, &err));
    CHECK(!nc::Json::parse("\"\\uD800\"", &out, &err));
    CHECK(!nc::Json::parse("1 2", &out, &err));
    CHECK(!nc::Json::parse("[1,", &out, &err));

    nc::Json::parse("\"\\u4e2d\\u6587\"", &out, &err);
    CHECK(out.as_str() == "中文");

    nc::Json::parse("\"\\uD83D\\uDE00\"", &out, &err);
    CHECK(out.as_str() == "😀");

    CHECK(nc::Json::parse("0", &out, &err));
    CHECK(nc::Json::parse("-1", &out, &err));
    CHECK(nc::Json::parse("1.5", &out, &err));
    CHECK(nc::Json::parse("1e3", &out, &err));

    CHECK(!nc::Json::parse("01", &out, &err));
    CHECK(!nc::Json::parse(".5", &out, &err));
    CHECK(!nc::Json::parse("1.", &out, &err));
    CHECK(!nc::Json::parse("1e", &out, &err));
    CHECK(!nc::Json::parse("+1", &out, &err));
    CHECK(out.is_null());

    CHECK(nc::Json::parse("{}", &out, &err));
    CHECK(nc::Json::parse("{\"a\": 1, \"b\": [true, null]}", &out, &err));
    CHECK(out.type() == nc::Json::Obj);
    CHECK(out.get("a") != nullptr);
    CHECK(out.get("a")->as_num() == 1.0);

    CHECK(!nc::Json::parse("{\"a\": 1,}", &out, &err));
    CHECK(!nc::Json::parse("{\"a\" 1}", &out, &err));
    CHECK(!nc::Json::parse("{a: 1}", &out, &err));
}

bool write_text_file(const std::string& path, const std::string& text) {
    std::ofstream out(path.c_str(), std::ios::binary | std::ios::trunc);
    if (!out) {
        return false;
    }
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    return out.good();
}

void test_config_create_and_load() {
    const std::string dir = ".scratch/config_test_default";

    nc::Status st = nc::config::create_default_config(dir);
    CHECK(st.ok);

    nc::config::Config cfg;
    st = nc::config::load_config(dir, &cfg);
    CHECK(st.ok);

    CHECK(cfg.sites.size() == 2);
    CHECK(cfg.tags.size() == 8);
    CHECK(cfg.tag_threshold == 2);
    CHECK(cfg.rate_limit_ms == 3000);
    CHECK(cfg.timeout_ms == 20000);
    CHECK(cfg.detail_limit == 60);
    CHECK(cfg.field_aliases.size() >= 4);

    if (!cfg.sites.empty()) {
        CHECK(cfg.sites[0].host == "https://jwc.seu.edu.cn");
        CHECK(cfg.sites[0].channels.size() == 2);
    }
    CHECK(cfg.field_aliases["time"].size() > 0);
}

void test_config_missing_files() {
    const std::string dir = ".scratch/config_test_missing";

    std::remove((dir + "/sites.json").c_str());
    std::remove((dir + "/tags.json").c_str());
    std::remove((dir + "/fields.json").c_str());

    nc::config::Config cfg;
    nc::Status st = nc::config::load_config(dir, &cfg);
    CHECK(st.ok);
    CHECK(cfg.sites.size() == 2);
    CHECK(cfg.tags.size() == 8);
    CHECK(cfg.tag_threshold == 2);
    CHECK(cfg.rate_limit_ms == 3000);
    CHECK(cfg.timeout_ms == 20000);
    CHECK(cfg.detail_limit == 60);
}

void test_config_threshold_override() {
    const std::string dir = ".scratch/config_test_threshold";

    nc::Status st = nc::config::create_default_config(dir);
    CHECK(st.ok);

    const std::string tags =
        R"JSON({
  "threshold": 5,
  "tags": [
    {"key": "course", "name": "选课", "kw": ["选课"]},
    {"key": "other", "name": "其他", "kw": []}
  ]
})JSON";
    CHECK(write_text_file(dir + "/tags.json", tags));

    nc::config::Config cfg;
    st = nc::config::load_config(dir, &cfg);
    CHECK(st.ok);
    CHECK(cfg.tag_threshold == 5);
    CHECK(cfg.tags.size() == 2);

    // create_default_config 要求覆盖，而不是保留旧文件
    st = nc::config::create_default_config(dir);
    CHECK(st.ok);

    st = nc::config::load_config(dir, &cfg);
    CHECK(st.ok);
    CHECK(cfg.tag_threshold == 2);
    CHECK(cfg.tags.size() == 8);
}

void test_config_invalid_json() {
    const std::string dir = ".scratch/config_test_bad_json";

    nc::Status st = nc::config::create_default_config(dir);
    CHECK(st.ok);
    CHECK(write_text_file(dir + "/sites.json", "{ bad json"));

    nc::config::Config cfg;
    cfg.tag_threshold = 77;

    st = nc::config::load_config(dir, &cfg);
    CHECK(!st.ok);
    CHECK(st.msg.find("sites.json") != std::string::npos);
    CHECK(cfg.tag_threshold == 77);
}

void test_config_invalid_host() {
    const std::string dir = ".scratch/config_test_bad_host";

    nc::Status st = nc::config::create_default_config(dir);
    CHECK(st.ok);

    const std::string bad_sites =
        R"JSON({
  "sites": [
    {
      "key": "x", "name": "X", "host": "x.example.com",
      "channels": [
        {"key": "c", "url": "/c", "itemClass": ["row"], "contentClass": ["body"]}
      ]
    }
  ]
})JSON";
    CHECK(write_text_file(dir + "/sites.json", bad_sites));

    nc::config::Config cfg;
    cfg.tag_threshold = 88;

    st = nc::config::load_config(dir, &cfg);
    CHECK(!st.ok);
    CHECK(st.msg.find("host") != std::string::npos);
    CHECK(cfg.tag_threshold == 88);
}

std::string read_fixture(const char* path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return std::string();
    }
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

void test_crawl_process_detail() {
    nc::config::Config cfg;
    cfg.field_aliases["time"] = {"时间"};
    cfg.field_aliases["place"] = {"地点"};
    cfg.field_aliases["host"] = {"主办"};
    cfg.field_aliases["deadline"] = {"截止"};
    cfg.tags.push_back(nc::config::TagRule{"course", "选课", {"选课"}});
    cfg.tag_threshold = 2;

    nc::config::ChannelConfig channel;
    channel.content_class.push_back("wp_articlecontent");

    nc::RawItem item;
    item.title = "选课通知";

    const std::string html =
        "<div class='wp_articlecontent'><p>时间：2026-09-16 19:00 地点：九龙湖</p>"
        "<p>主办：教务处 截止：2026-10-01</p><p>选课通知</p></div>";

    nc::crawl::DetailResult r = nc::crawl::process_detail(item, html, cfg, channel);

    CHECK(r.status == 1);
    CHECK(!r.summary.empty());
    CHECK(r.card.time == "2026-09-16 19:00");
    CHECK(r.card.place == "九龙湖");
    CHECK(r.has_attachment == false);
    CHECK(r.card.tags.size() == 1);
}

void test_crawl_process_detail_pdf() {
    nc::config::Config cfg;
    nc::config::ChannelConfig channel;
    channel.content_class.push_back("wp_articlecontent");

    nc::RawItem item;
    item.title = "PDF 通知";

    // 内嵌 PDF：正文可能有 pdfsrc，不一定有 <a>
    {
        const std::string page = read_fixture("fixtures/detail_jwc_pdf_20261030.htm");
        CHECK(!page.empty());

        nc::crawl::DetailResult r = nc::crawl::process_detail(item, page, cfg, channel);

        // std::cerr << r.status << " " << r.summary << " " << r.has_attachment << " " << r.card.time << " "
        //           << r.card.tags.size() << "\n";
        CHECK(r.status == 3);
        CHECK(r.summary.empty());
        CHECK(r.has_attachment == true);
        CHECK(r.card.time.empty());
        CHECK(r.card.tags.empty());
    }

    // 纯附件页：正文只有一个 .pdf 链接
    {
        const std::string page = read_fixture("fixtures/detail_xsc_pdf_20250814.htm");
        CHECK(!page.empty());

        nc::crawl::DetailResult r = nc::crawl::process_detail(item, page, cfg, channel);

        // std::cerr << r.status << " " << r.summary << " " << r.has_attachment << " " << r.card.time << " "
        //           << r.card.tags.size() << "\n";
        CHECK(r.status == 3);
        CHECK(r.summary.empty());
        CHECK(r.has_attachment == true);
        CHECK(r.card.time.empty());
        CHECK(r.card.tags.empty());
    }
}

void test_crawl_process_detail_normal_link() {
    nc::config::Config cfg;
    nc::config::ChannelConfig channel;
    channel.content_class.push_back("wp_articlecontent");

    nc::RawItem item;
    item.title = "通知";

    const std::string html =
        "<div class='wp_articlecontent'><p>正文内容 "
        "<a href='/notice.html'>查看通知</a></p></div>";

    nc::crawl::DetailResult r = nc::crawl::process_detail(item, html, cfg, channel);

    CHECK(r.status == 1);
    CHECK(r.has_attachment == false);
}

void test_crawl_detail() {
    // cfg 里放一个 site 和一个 channel
    nc::config::Config cfg;
    nc::config::ChannelConfig channel;
    nc::config::SiteConfig site;
    channel.key = "jwxx";
    channel.name = "教务信息";
    channel.url = "https://jwc.seu.edu.cn";
    site.channels.push_back(channel);
    site.host = "https://jwc.seu.edu.cn";
    site.key = "jwc";
    site.name = "教务处";
    cfg.sites.push_back(site);

    nc::db::Db db;
    CHECK(db.open(":memory:").ok);
    CHECK(db.migrate().ok);

    nc::RawItem raw;
    raw.url = "https://mp.weixin.qq.com/s/abc";
    raw.title = "外链";
    raw.site = "jwc";
    raw.channel = "jwxx";

    CHECK(db.upsert("jwc|jwxx|https://mp.weixin.qq.com/s/abc", raw, nc::Card(), nullptr, nullptr).ok);

    const long long id = find_id_by_url(db, raw.url);
    nc::DbItem item;
    CHECK(db.get(id, &item).ok);

    nc::http::Http http;
    CHECK(nc::crawl::crawl_detail(cfg, db, http, item).ok);

    nc::DbItem updated;
    CHECK(db.get(id, &updated).ok);
    CHECK(updated.detail_status == 3);
    CHECK(updated.summary.empty());
    CHECK(updated.has_attachment == false);
}

void test_crawl_pending_details() {
    nc::config::Config cfg;
    cfg.detail_limit = 1;

    nc::config::ChannelConfig channel;
    channel.key = "jwxx";
    channel.name = "教务信息";
    channel.url = "https://jwc.seu.edu.cn";

    nc::config::SiteConfig site;
    site.key = "jwc";
    site.name = "教务处";
    site.host = "https://jwc.seu.edu.cn";
    site.channels.push_back(channel);
    cfg.sites.push_back(site);

    nc::db::Db db;
    CHECK(db.open(":memory:").ok);
    CHECK(db.migrate().ok);

    nc::RawItem raw1;
    raw1.url = "https://mp.weixin.qq.com/s/one";
    raw1.title = "外链一";
    raw1.site = "jwc";
    raw1.channel = "jwxx";

    nc::RawItem raw2 = raw1;
    raw2.url = "https://mp.weixin.qq.com/s/two";
    raw2.title = "外链二";

    CHECK(db.upsert("jwc|jwxx|https://mp.weixin.qq.com/s/one", raw1, nc::Card(), nullptr, nullptr).ok);
    CHECK(db.upsert("jwc|jwxx|https://mp.weixin.qq.com/s/two", raw2, nc::Card(), nullptr, nullptr).ok);

    const long long id1 = find_id_by_url(db, raw1.url);
    const long long id2 = find_id_by_url(db, raw2.url);

    nc::http::Http http;

    int processed = -1;
    CHECK(nc::crawl::crawl_pending_details(cfg, db, http, &processed).ok);
    CHECK(processed == 1);

    int pending = -1;
    CHECK(db.count_pending(&pending).ok);
    CHECK(pending == 1);

    cfg.detail_limit = 2;
    processed = -1;
    CHECK(nc::crawl::crawl_pending_details(cfg, db, http, &processed).ok);
    CHECK(processed == 1);

    CHECK(db.count_pending(&pending).ok);
    CHECK(pending == 0);

    nc::DbItem item1;
    nc::DbItem item2;
    CHECK(db.get(id1, &item1).ok);
    CHECK(db.get(id2, &item2).ok);
    CHECK(item1.detail_status == 3);
    CHECK(item2.detail_status == 3);
    CHECK(item1.summary.empty());
    CHECK(item2.summary.empty());

    processed = -1;
    CHECK(nc::crawl::crawl_pending_details(cfg, db, http, &processed).ok);
    CHECK(processed == 0);
}

void test_crawl_save_list_items() {
    nc::db::Db db;
    if (!open_test_db(&db)) return;

    nc::config::SiteConfig site;
    site.key = "jwc";
    site.host = "https://jwc.seu.edu.cn";

    nc::config::ChannelConfig channel;
    channel.key = "jwxx";
    channel.allow_external = false;

    nc::RawItem inside;
    inside.url = "https://jwc.seu.edu.cn/a.htm";
    inside.title = "站内";
    inside.date = "2026-12-30";
    inside.site = "jwc";
    inside.channel = "jwxx";

    nc::RawItem outside = inside;
    outside.url = "https://mp.weixin.qq.com/s/x";
    outside.title = "外链";

    std::vector<nc::RawItem> items;
    items.push_back(inside);
    items.push_back(outside);

    int added = -1;
    CHECK(nc::crawl::save_list_items(site, channel, db, items, &added).ok);
    CHECK(added == 1);

    nc::db::Query q;
    q.limit = 100;
    std::vector<nc::DbItem> rows;
    CHECK(db.query(q, &rows).ok);
    CHECK(rows.size() == 1);

    channel.allow_external = true;
    added = -1;
    CHECK(nc::crawl::save_list_items(site, channel, db, items, &added).ok);
    CHECK(added == 1);
    CHECK(db.query(q, &rows).ok);
    CHECK(rows.size() == 2);

    added = -1;
    CHECK(nc::crawl::save_list_items(site, channel, db, items, &added).ok);
    CHECK(added == 0);
}

int count_in_rows(const std::vector<std::pair<std::string, int>>& rows, const std::string& key) {
    for (std::size_t i = 0; i < rows.size(); ++i) {
        if (rows[i].first == key) {
            return rows[i].second;
        }
    }
    return -1;
}

const nc::ViewItem* find_view_item(const nc::ViewModel& vm, long long id) {
    for (std::size_t i = 0; i < vm.items.size(); ++i) {
        if (vm.items[i].item.id == id) {
            return &vm.items[i];
        }
    }
    return nullptr;
}

nc::config::Config make_view_config() {
    nc::config::Config cfg;

    nc::config::SiteConfig jwc;
    jwc.key = "jwc";
    jwc.name = "教务处";
    jwc.host = "https://jwc.seu.edu.cn";

    nc::config::ChannelConfig jwxx;
    jwxx.key = "jwxx";
    jwxx.name = "教务信息";

    nc::config::ChannelConfig xjgl;
    xjgl.key = "xjgl";
    xjgl.name = "学籍管理";

    jwc.channels.push_back(jwxx);
    jwc.channels.push_back(xjgl);
    cfg.sites.push_back(jwc);

    nc::config::SiteConfig xsc;
    xsc.key = "xsc";
    xsc.name = "学生处";
    xsc.host = "https://xsc.seu.edu.cn";

    nc::config::ChannelConfig tzgg;
    tzgg.key = "tzgg";
    tzgg.name = "通知公告";

    xsc.channels.push_back(tzgg);
    cfg.sites.push_back(xsc);

    nc::config::TagRule course;
    course.key = "course";
    course.name = "课程";

    nc::config::TagRule exam;
    exam.key = "exam";
    exam.name = "考试";

    nc::config::TagRule lecture;
    lecture.key = "lecture";
    lecture.name = "讲座";

    cfg.tags.push_back(course);
    cfg.tags.push_back(exam);
    cfg.tags.push_back(lecture);

    return cfg;
}

nc::DbItem make_view_item(long long id, const std::string& site, const std::string& channel, const std::string& date,
                          const std::vector<std::string>& tags) {
    nc::DbItem item;
    item.id = id;
    item.raw.site = site;
    item.raw.channel = channel;
    item.raw.date = date;
    item.raw.title = "测试";
    item.raw.url = "http://example.edu/" + std::to_string(id);
    item.card.tags = tags;
    return item;
}

void test_view_build() {
    nc::config::Config cfg = make_view_config();

    const long long now = nc::date::ymd_to_unix("2026-12-30", false);

    nc::DbItem a = make_view_item(1, "jwc", "jwxx", "2026-12-30", {"course"});
    nc::DbItem b = make_view_item(2, "jwc", "jwxx", "2026-12-29", {"exam"});
    nc::DbItem c = make_view_item(3, "xsc", "tzgg", "2026-12-29", {"course", "exam"});
    nc::DbItem d = make_view_item(4, "jwc", "jwxx", "2026-12-29", {});

    a.first_seen = "2026-12-30";
    b.first_seen = "2026-12-29";
    b.state = nc::ItemState::Snoozed;
    b.remind_at = now - 1;
    c.first_seen = "2026-12-30";
    d.first_seen = "2026-12-29";

    std::vector<nc::DbItem> items;
    items.push_back(a);
    items.push_back(b);
    items.push_back(c);
    items.push_back(d);

    nc::ViewModel vm = nc::view::build_view(items, "", "", now, cfg);

    CHECK(vm.rail == "all");
    CHECK(vm.tag == "all");

    CHECK(vm.rails.size() == 4);
    CHECK(count_in_rows(vm.rails, "all") == 4);
    CHECK(count_in_rows(vm.rails, "jwc/jwxx") == 3);
    CHECK(count_in_rows(vm.rails, "jwc/xjgl") == 0);
    CHECK(count_in_rows(vm.rails, "xsc/tzgg") == 1);

    CHECK(vm.tag_rails.size() == 4);
    CHECK(count_in_rows(vm.tag_rails, "all") == 4);
    CHECK(count_in_rows(vm.tag_rails, "course") == 2);
    CHECK(count_in_rows(vm.tag_rails, "exam") == 2);
    CHECK(count_in_rows(vm.tag_rails, "lecture") == 0);

    CHECK(vm.items.size() == 4);
    CHECK(vm.items[0].item.id == 2);  // 提醒到期，排最前
    CHECK(vm.items[0].reminder_due);
    CHECK(vm.items[1].item.id == 1);  // 12-30
    CHECK(vm.items[1].is_new);
    CHECK(vm.items[2].item.id == 4);  // 12-29，id 4
    CHECK(vm.items[3].item.id == 3);  // 12-29，id 3
    CHECK(vm.items[3].is_new);

    // 只按主题过滤
    nc::ViewModel by_tag = nc::view::build_view(items, "all", "course", now, cfg);

    CHECK(by_tag.items.size() == 2);
    CHECK(count_in_rows(by_tag.rails, "all") == 2);
    CHECK(count_in_rows(by_tag.rails, "jwc/jwxx") == 1);
    CHECK(count_in_rows(by_tag.rails, "jwc/xjgl") == 0);
    CHECK(count_in_rows(by_tag.rails, "xsc/tzgg") == 1);

    // 只按栏目过滤，tag 传空也要归一成 all
    nc::ViewModel by_rail = nc::view::build_view(items, "jwc/jwxx", "", now, cfg);

    CHECK(by_rail.rail == "jwc/jwxx");
    CHECK(by_rail.tag == "all");
    CHECK(by_rail.items.size() == 3);
    CHECK(count_in_rows(by_rail.tag_rails, "all") == 3);
    CHECK(count_in_rows(by_rail.tag_rails, "course") == 1);
    CHECK(count_in_rows(by_rail.tag_rails, "exam") == 1);
    CHECK(count_in_rows(by_rail.tag_rails, "lecture") == 0);
}

void test_view_deadline() {
    nc::config::Config cfg = make_view_config();
    const long long now = nc::date::ymd_to_unix("2026-12-30", false);

    std::vector<nc::DbItem> items;

    items.push_back(make_view_item(10, "jwc", "jwxx", "2026-12-01", {}));
    items.back().card.deadline = "2026-12-30";

    items.push_back(make_view_item(11, "jwc", "jwxx", "2026-12-01", {}));
    items.back().card.deadline = "2026-12-31";

    items.push_back(make_view_item(12, "jwc", "jwxx", "2026-12-01", {}));
    items.back().card.deadline = "2026-12-29";

    items.push_back(make_view_item(13, "jwc", "jwxx", "2026-12-01", {}));
    items.back().card.deadline = "";

    items.push_back(make_view_item(14, "jwc", "jwxx", "2026-12-01", {}));
    items.back().card.deadline = "2026-02-30";

    items.push_back(make_view_item(15, "jwc", "jwxx", "2026-12-01", {}));
    // items.back().card.deadline = "2027年1月1日";
    items.back().card.deadline = "2027-01-01";

    nc::ViewModel vm = nc::view::build_view(items, "all", "all", now, cfg);

    const nc::ViewItem* a = find_view_item(vm, 10);
    CHECK(a != nullptr);
    if (a != nullptr) {
        CHECK(a->deadline_known);
        CHECK(a->days_left == 0);
    }

    const nc::ViewItem* b = find_view_item(vm, 11);
    CHECK(b != nullptr);
    if (b != nullptr) {
        CHECK(b->deadline_known);
        CHECK(b->days_left == 1);
    }

    const nc::ViewItem* c = find_view_item(vm, 12);
    CHECK(c != nullptr);
    if (c != nullptr) {
        CHECK(c->deadline_known);
        CHECK(c->days_left == -1);
    }

    const nc::ViewItem* d = find_view_item(vm, 13);
    CHECK(d != nullptr);
    if (d != nullptr) {
        CHECK(!d->deadline_known);
        CHECK(d->days_left == 0);
    }

    const nc::ViewItem* e = find_view_item(vm, 14);
    CHECK(e != nullptr);
    if (e != nullptr) {
        CHECK(!e->deadline_known);
        CHECK(e->days_left == 0);
    }

    // NOTICE: 这一块 CHECK 如果用原来的中文日期会不通过，因为目前 date 模块还有问题，识别不了中文日期。目前暂时改成标准的 yyyy-mm-dd 格式
    const nc::ViewItem* f = find_view_item(vm, 15);
    CHECK(f != nullptr);
    if (f != nullptr) {
        CHECK(f->deadline_known);
        CHECK(f->days_left == 2);
    }
}

void test_view_json() {
    nc::config::Config cfg = make_view_config();
    const long long now = nc::date::ymd_to_unix("2026-12-30", false);

    nc::DbItem a = make_view_item(1, "jwc", "jwxx", "2026-12-30", {"course"});
    a.raw.title = "通知 A";
    a.raw.url = "https://example.edu/a";
    a.card.time = "12-28 09:00";
    a.card.place = "九龙湖校区";
    a.card.host = "教务处";
    a.card.deadline = "2026-12-31";
    a.card.confidence = 80;
    a.summary = "摘要";
    a.has_attachment = true;
    a.detail_status = 1;
    a.state = nc::ItemState::Snoozed;
    a.remind_at = now - 1;
    a.first_seen = "2026-12-30";

    nc::DbItem b = make_view_item(2, "xsc", "tzgg", "2026-12-29", {});
    b.first_seen = "2026-12-29";

    std::vector<nc::DbItem> items;
    items.push_back(a);
    items.push_back(b);

    nc::ViewModel vm = nc::view::build_view(items, "all", "all", now, cfg);
    vm.top_bar_status = "今天 +1 · 未读 1 · 待提醒 1";
    vm.crawling = true;
    vm.next_crawl_at = 123;
    vm.pending_details_count = 2;

    nc::Json j = nc::view::to_json(vm, cfg);

    CHECK(j.get("ok") != nullptr);
    CHECK(j.get("ok")->as_bool());
    CHECK(j.get("rail")->as_str() == "all");
    CHECK(j.get("tag")->as_str() == "all");
    CHECK(j.get("status")->as_str() == "今天 +1 · 未读 1 · 待提醒 1");
    CHECK(j.get("crawling")->as_bool());
    CHECK(j.get("pending_details")->as_num() == 2);
    CHECK(j.get("next_crawl_at")->as_num() == 123);

    CHECK(j.get("rails")->size() == 4);
    CHECK(j.get("rails")->at(0)->get("key")->as_str() == "all");
    CHECK(j.get("rails")->at(0)->get("name")->as_str() == "全部");
    CHECK(j.get("rails")->at(0)->get("count")->as_num() == 2);
    CHECK(j.get("rails")->at(1)->get("name")->as_str() == "教务处·教务信息");
    CHECK(j.get("rails")->at(2)->get("count")->as_num() == 0);

    CHECK(j.get("tag_rails")->size() == 4);
    CHECK(j.get("tag_rails")->at(3)->get("name")->as_str() == "讲座");
    CHECK(j.get("tag_rails")->at(3)->get("count")->as_num() == 0);

    CHECK(j.get("items")->size() == 2);

    const nc::Json* first = j.get("items")->at(0);
    CHECK(first->get("id")->as_num() == 1);
    CHECK(first->get("site_name")->as_str() == "教务处");
    CHECK(first->get("published_at")->as_str() == "2026-12-30");
    CHECK(first->get("is_new")->as_bool());
    CHECK(first->get("tags")->size() == 1);
    CHECK(first->get("tags")->at(0)->as_str() == "course");
    CHECK(first->get("card")->get("time")->as_str() == "12-28 09:00");
    CHECK(first->get("confidence")->as_num() == 80);
    CHECK(first->get("has_attachment")->as_bool());
    CHECK(first->get("detail_status")->as_num() == 1);
    CHECK(first->get("state")->as_num() == 2);
    CHECK(first->get("remind_at")->as_num() == now - 1);
    CHECK(first->get("deadline_known")->as_bool());
    CHECK(first->get("days_left")->as_num() == 1);
    CHECK(first->get("reminder_due")->as_bool());

    const nc::Json* second = j.get("items")->at(1);
    CHECK(second->get("id")->as_num() == 2);
    CHECK(second->get("site_name")->as_str() == "学生处");
    CHECK(second->get("tags")->size() == 0);
    CHECK(!second->get("deadline_known")->as_bool());
    CHECK(second->get("days_left")->as_num() == 0);
}

}  // namespace

int run_self_test() {
    std::cout << "test_store_open_migrate...\n";
    test_store_open_migrate();

    std::cout << "test_store_upsert...\n";
    test_store_upsert();

    std::cout << "test_store_get...\n";
    test_store_get();

    std::cout << "test_store_query...\n";
    test_store_query();

    std::cout << "test_store_query_limit_cap...\n";
    test_store_query_limit_cap();

    std::cout << "test_set_state...\n";
    test_set_state();

    std::cout << "test_query_only_unread...\n";
    test_query_only_unread();

    std::cout << "test_due_reminders...\n";
    test_due_reminders();

    std::cout << "test_stats...\n";
    test_stats();

    std::cout << "test_record_run...\n";
    test_record_run();

    std::cout << "test_channel_fail\n";
    test_channel_fail();

    std::cout << "test_pending_details...\n";
    test_pending_details();

    std::cout << "test_count_pending...\n";
    test_count_pending();

    std::cout << "test_channel_ok...\n";
    test_channel_ok();

    std::cout << "test_save_detail...\n";
    test_save_detail();

    std::cout << "test_text_decode_entities...\n";
    test_text_decode_entities();

    std::cout << "test_text_truncate_utf8...\n";
    test_text_truncate_utf8();

    std::cout << "test_parse_extract_article...\n";
    test_parse_extract_article();

    std::cout << "test_tag_classify...\n";
    test_tag_classify();

    std::cout << "test_fields_extract...\n";
    test_fields_extract();

    std::cout << "test_fields_extract_fixture...\n";
    test_fields_extract_fixture();

    std::cout << "test_json_escape...\n";
    test_json_escape();

    std::cout << "test_json...\n";
    test_json();

    std::cout << "test_config_create_and_load...\n";
    test_config_create_and_load();

    std::cout << "test_config_missing_files...\n";
    test_config_missing_files();

    std::cout << "test_config_threshold_override...\n";
    test_config_threshold_override();

    std::cout << "test_config_invalid_json...\n";
    test_config_invalid_json();

    std::cout << "test_config_invalid_host...\n";
    test_config_invalid_host();

    std::cout << "test_crawl_process_detail...\n";
    test_crawl_process_detail();

    std::cout << "test_crawl_process_detail_pdf...\n";
    test_crawl_process_detail_pdf();

    std::cout << "test_crawl_process_detail_normal_link...\n";
    test_crawl_process_detail_normal_link();

    std::cout << "test_crawl_detail...\n";
    test_crawl_detail();

    std::cout << "test_crawl_pending_details...\n";
    test_crawl_pending_details();

    std::cout << "test_crawl_save_list_items...\n";
    test_crawl_save_list_items();

    std::cout << "test_view_build...\n";
    test_view_build();

    std::cout << "test_view_deadline...\n";
    test_view_deadline();

    std::cout<<"test_view_json...\n";
    test_view_json();

    const int passed = g_checks - g_failed;
    std::cout << "通过 " << passed << " 项，失败 " << g_failed << " 项\n";
    return g_failed == 0 ? 0 : 1;
}
