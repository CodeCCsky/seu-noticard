#include <cstddef>
#include <iostream>
#include <string>
#include <vector>

#include "util/date.h"
#include "store/db.h"
#include "util/status.h"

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

    const int passed = g_checks - g_failed;
    std::cout << "通过 " << passed << " 项，失败 " << g_failed << " 项\n";
    return g_failed == 0 ? 0 : 1;
}
