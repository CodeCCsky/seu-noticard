#include "util/status.h"
#include "util/date.h"
#include "util/text.h"
#include "store/db.h"
#include "sqlite3.h"

#include <windows.h>
#include <cstdint>
#include <cstddef>
#include <memory>
#include <string>

namespace nc {
namespace db {

namespace {

const char* const kItemColumns = R"SQL(id, site, channel, url, title, published_at, first_seen,
 last_seen, changed_count, state, remind_at, snooze_count, card_time, card_place, card_host, card_deadline, tags,
 card_source, card_confidence, summary, detail_status, detail_tries, detail_at, has_attachment)SQL";

class Stmt {
public:
    Stmt() : stmt_(nullptr) {}
    ~Stmt() {
        if (stmt_ != nullptr) {
            ::sqlite3_finalize(stmt_);
        }
    }
    Stmt(const Stmt&) = delete;
    Stmt& operator=(const Stmt&) = delete;

    Status prepare(sqlite3* db, const char* sql) {
        const int rc = ::sqlite3_prepare_v2(db, sql, -1, &stmt_, nullptr);
        if (rc != SQLITE_OK) {
            return Status::Error(::sqlite3_errmsg(db));
        }
        return Status::Ok();
    }

    // 已严肃学习可变参数，虽然是从网上查到的基础上改巴改巴来的（反正能用）。大概类似 Python 的
    // *args、*kwags？template 有点魔法在里面的，C++ 17 好像还有个折叠表达式，更是魔法来的（？）

    // 需要检查 SQL 列顺序和参数顺序对不对的上！
    template <typename... Args>
    Status bind_all(const Args&... args) {
        return bind_all_at(1, args...);
    }

    // 虽然给资源守卫加除了守卫外的职责好像有点怪？但是一个个手写 sqlite3_bind_text 太折磨了...

    Status bind_text(int index, const std::string& value) {
        if (stmt_ == nullptr) {
            return Status::Error("stmt_ not prepared");
        }
        int rc = ::sqlite3_bind_text(stmt_, index, value.c_str(), static_cast<int>(value.size()), SQLITE_TRANSIENT);
        if (rc != SQLITE_OK) {
            return Status::Error(::sqlite3_errmsg(sqlite3_db_handle(stmt_)));
        }
        return Status::Ok();
    }

    Status bind_int(int index, int value) {
        if (stmt_ == nullptr) {
            return Status::Error("stmt_ not prepared");
        }
        int rc = ::sqlite3_bind_int(stmt_, index, value);
        if (rc != SQLITE_OK) {
            return Status::Error(::sqlite3_errmsg(sqlite3_db_handle(stmt_)));
        }
        return Status::Ok();
    }

    Status bind_int64(int index, sqlite3_int64 value) {
        if (stmt_ == nullptr) {
            return Status::Error("stmt_ not prepared");
        }
        int rc = ::sqlite3_bind_int64(stmt_, index, value);
        if (rc != SQLITE_OK) {
            return Status::Error(::sqlite3_errmsg(sqlite3_db_handle(stmt_)));
        }
        return Status::Ok();
    }

    sqlite3_stmt* get() const { return stmt_; }

    void reset() {
        if (stmt_ != nullptr) {
            ::sqlite3_reset(stmt_);
            ::sqlite3_clear_bindings(stmt_);
        }
    }

private:
    sqlite3_stmt* stmt_;

    Status bind_all_at(int) { return Status::Ok(); }

    template <typename T, typename... Rest>
    Status bind_all_at(int index, const T& value, const Rest&... rest) {
        Status st = bind_one(index, value);
        if (!st) return st;
        return bind_all_at(index + 1, rest...);  // 好像是什么递归展开之类的
    }

    Status bind_one(int index, const std::string& value) { return bind_text(index, value); }
    Status bind_one(int index, const char* value) {
        return bind_text(index, value == nullptr ? std::string() : std::string(value));
    }
    Status bind_one(int index, int value) { return bind_int(index, value); }
    Status bind_one(int index, sqlite3_int64 value) { return bind_int64(index, value); }
};

std::wstring widen_utf8(const std::string& s) {
    if (s.empty()) {
        return std::wstring();
    }
    const int n = ::MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) {
        return std::wstring();
    }
    std::wstring w(static_cast<std::size_t>(n), L'\0');
    if (::MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &w[0], n) <= 0) {
        return std::wstring();
    }
    return w;
}

Status ensure_parent_dir(const std::string& path) {
    const std::size_t slash_pos = path.find_last_of("/\\");
    if (slash_pos == std::string::npos) {
        return Status::Ok();
    }
    const std::string parent = path.substr(0, slash_pos);
    if (parent.empty() || (parent.size() == 2 && parent[1] == ':')) {
        return Status::Ok();  // 没有父目录或是已经是盘符根目录
    }

    const std::wstring w = widen_utf8(parent);
    if (w.empty()) {
        return Status::Error("数据目录不是合法 UTF-8");
    }

    for (std::size_t i = 0; i < w.size(); i++) {
        if (w[i] != L'/' && w[i] != L'\\') {
            continue;
        }
        if (i == 0 || w[i - 1] == L'/' || w[i - 1] == L'\\') {
            continue;
        }
        const std::wstring part = w.substr(0, i);
        if (part.size() == 2 && part[1] == L':') {
            continue;
        }
        if (!::CreateDirectoryW(part.c_str(), nullptr)) {
            const DWORD code = ::GetLastError();
            if (code != ERROR_ALREADY_EXISTS) {
                return Status::Error("无法创建数据目录（Win32 错误 " + std::to_string(code) + "）");
            }
        }
    }
    if (!::CreateDirectoryW(w.c_str(), nullptr)) {
        const DWORD code = ::GetLastError();
        if (code != ERROR_ALREADY_EXISTS) {
            return Status::Error("无法创建数据目录（Win32 错误 " + std::to_string(code) + "）");
        }
    }
    return Status::Ok();
}

std::uint32_t title_hash(const std::string& title) {
    // FNV-1a 32 位，应该够用，问了下 AI，单次标题变化碰撞的概率是 1/2^32，要是真能碰撞，那真就撞大运了 =/
    std::uint32_t h = 2166136261u;
    for (std::size_t i = 0; i < title.size(); ++i) {
        h ^= static_cast<unsigned char>(title[i]);
        h *= 16777619u;
    }
    return h;
}

bool card_empty(const Card& card) {
    return card.time.empty() && card.place.empty() && card.host.empty() && card.deadline.empty() && card.tags.empty();
}

std::string join_tags(const std::vector<std::string>& tags) {
    std::string out;
    for (auto tag : tags) {
        if (!out.empty()) {
            out.push_back(',');
        }
        std::string part = text::trim(tag);
        if (!part.empty()) {
            out += part;
        }
    }
    return out;
}

std::vector<std::string> split_tags(const std::string& txt) {
    std::vector<std::string> tags;
    std::size_t start = 0;
    while (start < txt.size()) {
        std::size_t comma_pos = txt.find(',', start);
        if (comma_pos == std::string::npos) {
            tags.push_back(text::trim((txt.substr(start))));
            break;
        }
        if (comma_pos > start) {
            tags.push_back(text::trim(txt.substr(start, comma_pos - start)));
        }
        start = comma_pos + 1;
    }
    return tags;
}

std::string text_column(sqlite3_stmt* stmt, int column) {
    const unsigned char* p = ::sqlite3_column_text(stmt, column);
    if (p == nullptr) {
        return std::string();
    }
    return std::string(reinterpret_cast<const char*>(p));
}

void fill_item(sqlite3_stmt* stmt, DbItem* out) {
    out->id = ::sqlite3_column_int64(stmt, 0);
    out->raw.site = text_column(stmt, 1);
    out->raw.channel = text_column(stmt, 2);
    out->raw.url = text_column(stmt, 3);
    out->raw.title = text_column(stmt, 4);
    out->raw.date = text_column(stmt, 5);
    out->first_seen = text_column(stmt, 6);
    out->last_seen = text_column(stmt, 7);
    out->changed_count = ::sqlite3_column_int(stmt, 8);
    out->state = static_cast<ItemState>(::sqlite3_column_int(stmt, 9));
    out->remind_at = ::sqlite3_column_int64(stmt, 10);
    out->snooze_count = ::sqlite3_column_int(stmt, 11);
    out->card.time = text_column(stmt, 12);
    out->card.place = text_column(stmt, 13);
    out->card.host = text_column(stmt, 14);
    out->card.deadline = text_column(stmt, 15);
    out->card.tags = split_tags(text_column(stmt, 16));
    out->card.source = ::sqlite3_column_int(stmt, 17);
    out->card.confidence = ::sqlite3_column_int(stmt, 18);
    out->summary = text_column(stmt, 19);
    out->detail_status = ::sqlite3_column_int(stmt, 20);
    out->detail_tries = ::sqlite3_column_int(stmt, 21);
    out->detail_at = ::sqlite3_column_int64(stmt, 22);
    out->has_attachment = ::sqlite3_column_int(stmt, 23) != 0;
}

}  // namespace

struct Db::Impl {
    sqlite3* db = nullptr;

    ~Impl() {
        if (db != nullptr) {
            ::sqlite3_close(db);
        }
    }
};

Db::Db() : p_(std::make_unique<Impl>()) {}
Db::~Db() = default;

Status Db::open(const std::string& path) {
    if (p_->db != nullptr) {
        return Status::Error("database already open");
    }
    if (path.empty()) {
        return Status::Error("database path is empty");
    }
    if (path != ":memory:") {
        Status result = ensure_parent_dir(path);
        if (!result) {
            return result;
        }
    }

    sqlite3* db = nullptr;
    int rc = ::sqlite3_open(path.c_str(), &db);
    if (rc != SQLITE_OK) {
        std::string err = db != nullptr ? ::sqlite3_errmsg(db) : "sqlite3_open failed";
        if (db != nullptr) {
            ::sqlite3_close(db);
        }
        return Status::Error(err);
    }

    const char* const pragmas[] = {
        "PRAGMA busy_timeout=5000;",
        "PRAGMA journal_mode=WAL;",  // 读写并发
        "PRAGMA foreign_keys=ON;",
    };
    for (const char* sql : pragmas) {
        char* msg = nullptr;
        if (::sqlite3_exec(db, sql, nullptr, nullptr, &msg) != SQLITE_OK) {
            std::string err = msg != nullptr ? msg : ::sqlite3_errmsg(db);
            if (msg != nullptr) {
                ::sqlite3_free(msg);
            }
            ::sqlite3_close(db);
            return Status::Error(err);
        }
        if (msg != nullptr) {
            ::sqlite3_free(msg);
        }
    }
    p_->db = db;
    return Status::Ok();
}

Status Db::migrate() {
    if (p_->db == nullptr) {
        return Status::Error("database not open");
    }

    // 命令太长了，遂严肃学习了原始字面量的用法，感觉回到了 Python 用 """ 的快乐时光（？）
    const char* const sql = R"SQL(
    CREATE TABLE IF NOT EXISTS items (
  id            INTEGER PRIMARY KEY AUTOINCREMENT,
  item_key      TEXT NOT NULL UNIQUE,   -- site|channel|归一化URL，去重唯一依据
  site          TEXT NOT NULL,
  channel       TEXT NOT NULL,
  url           TEXT NOT NULL,
  title         TEXT NOT NULL,
  title_hash    INTEGER NOT NULL,       -- 判断"官网是否改了标题"
  published_at  TEXT,                   -- 'YYYY-MM-DD'以列表页日期为准
  first_seen    TEXT NOT NULL,
  last_seen     TEXT NOT NULL,
  changed_count INTEGER NOT NULL DEFAULT 0,
  state         INTEGER NOT NULL DEFAULT 0,   -- 0新 1已读 2稍后提醒 3隐藏
  remind_at     INTEGER NOT NULL DEFAULT 0,
  snooze_count  INTEGER NOT NULL DEFAULT 0,
  card_time     TEXT, card_place TEXT, card_host TEXT, card_deadline TEXT,
  tags          TEXT,                   -- 逗号分隔
  card_source   INTEGER NOT NULL DEFAULT 0,
  card_confidence INTEGER NOT NULL DEFAULT 0,
  summary       TEXT,                   -- 正文前 200 个字符
  detail_status INTEGER NOT NULL DEFAULT 0,  -- 0待抓 1成功 2失败 3跳过
  detail_tries  INTEGER NOT NULL DEFAULT 0,
  detail_at     INTEGER NOT NULL DEFAULT 0,  -- Unix 秒
  has_attachment INTEGER NOT NULL DEFAULT 0
);
CREATE INDEX IF NOT EXISTS idx_items_pub    ON items(published_at DESC);
CREATE INDEX IF NOT EXISTS idx_items_rail   ON items(site, channel);
CREATE INDEX IF NOT EXISTS idx_items_due    ON items(remind_at);
CREATE INDEX IF NOT EXISTS idx_items_detail ON items(detail_status, published_at DESC);

CREATE TABLE IF NOT EXISTS crawl_runs (
  id INTEGER PRIMARY KEY AUTOINCREMENT,
  started_at TEXT, finished_at TEXT, site TEXT, channel TEXT,
  pages INTEGER, parsed INTEGER, added INTEGER, ok INTEGER, error TEXT
);

CREATE TABLE IF NOT EXISTS channel_state (
  channel_key TEXT PRIMARY KEY,         -- 'jwc/jwxx'
  last_ok_at TEXT, fail_streak INTEGER NOT NULL DEFAULT 0,
  last_error TEXT, watermark TEXT
);)SQL";

    char* msg = nullptr;
    if (::sqlite3_exec(p_->db, sql, nullptr, nullptr, &msg) != SQLITE_OK) {
        std::string err = msg != nullptr ? msg : ::sqlite3_errmsg(p_->db);
        if (msg != nullptr) {
            ::sqlite3_free(msg);
        }
        return Status::Error(err);
    }
    if (msg != nullptr) {
        ::sqlite3_free(msg);
    }
    return Status::Ok();
}

Status Db::upsert(const std::string& item_key, const RawItem& it, const Card& card, bool* added, bool* changed) {
    if (item_key.empty()) {
        return Status::Error("item_key empty");
    }

    if (added != nullptr) *added = false;
    if (changed != nullptr) *changed = false;
    std::string today = date::now_string(false);
    std::uint32_t new_title_hash = title_hash(it.title);

    Stmt select;
    Status select_state = select.prepare(p_->db, R"SQL(SELECT id, title_hash, published_at, card_time,
 card_place, card_host, card_deadline, tags, card_source, card_confidence
 FROM items WHERE item_key = ? LIMIT 1)SQL");

    if (!select_state) {
        return select_state;
    }

    Status b = select.bind_text(1, item_key);
    if (!b) return b;
    int rc = sqlite3_step(select.get());
    if (rc == SQLITE_ROW) {  // 查到已有记录，更新
        const sqlite3_int64 id = ::sqlite3_column_int64(select.get(), 0);
        const sqlite3_int64 old_hash = ::sqlite3_column_int64(select.get(), 1);
        const std::string old_published = text_column(select.get(), 2);
        const std::string old_card_time = text_column(select.get(), 3);
        const std::string old_card_place = text_column(select.get(), 4);
        const std::string old_card_host = text_column(select.get(), 5);
        const std::string old_card_deadline = text_column(select.get(), 6);
        const std::string old_tags = text_column(select.get(), 7);
        const int old_source = ::sqlite3_column_int(select.get(), 8);
        const int old_confidence = ::sqlite3_column_int(select.get(), 9);
        select.reset();

        const bool title_changed = old_hash != static_cast<sqlite3_int64>(new_title_hash);
        const bool empty_card = card_empty(card);
        const std::string published = it.date.empty() ? old_published : it.date;
        const std::string card_time = empty_card ? old_card_time : card.time;
        const std::string card_place = empty_card ? old_card_place : card.place;
        const std::string card_host = empty_card ? old_card_host : card.host;
        const std::string card_deadline = empty_card ? old_card_deadline : card.deadline;
        const std::string tags = empty_card ? old_tags : join_tags(card.tags);
        const int source = empty_card ? old_source : card.source;
        const int confidence = empty_card ? old_confidence : card.confidence;

        std::string sql_update = R"SQL(UPDATE items SET title = ?, published_at = ?, title_hash = ?, last_seen = ?,
 card_time = ?, card_place = ?, card_host = ?, card_deadline = ?, tags = ?,
 card_source = ?, card_confidence = ?)SQL";
        if (title_changed) {
            sql_update += ", changed_count = changed_count + 1, detail_status = 0, detail_tries = 0";
        }
        sql_update += " WHERE id = ?";

        Stmt update;
        Status st = update.prepare(p_->db, sql_update.c_str());
        if (!st) return st;

        st = update.bind_all(it.title, published, static_cast<sqlite3_int64>(new_title_hash), today, card_time,
                             card_place, card_host, card_deadline, tags, source, confidence, id);
        if (!st) return st;

        const int upd_rc = ::sqlite3_step(update.get());
        if (upd_rc != SQLITE_DONE) {
            return Status::Error(::sqlite3_errmsg(p_->db));
        }
        if (::sqlite3_changes(p_->db) == 0) return Status::Error("update affected 0 rows");
        if (changed != nullptr) *changed = title_changed;
        return Status::Ok();

    } else if (rc == SQLITE_DONE) {  // 查不到，需要 INSERT
        Stmt insert;
        Status st = insert.prepare(p_->db, R"SQL(
INSERT INTO items (
    item_key, site, channel, url, title, title_hash,
    published_at, first_seen, last_seen,
    card_time, card_place, card_host, card_deadline, tags,
    card_source, card_confidence
) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?))SQL");

        if (!st) return st;

        st = insert.bind_all(item_key, it.site, it.channel, it.url, it.title,
                             static_cast<sqlite3_int64>(new_title_hash), it.date, today, today, card.time, card.place,
                             card.host, card.deadline, join_tags(card.tags), card.source, card.confidence);
        if (!st) return st;

        const int ins_rc = ::sqlite3_step(insert.get());
        if (ins_rc != SQLITE_DONE) {
            return Status::Error(::sqlite3_errmsg(p_->db));
        }
        if (added != nullptr) *added = true;
        return Status::Ok();

    } else {
        return Status::Error(sqlite3_errmsg(p_->db));
    }
}

Status Db::query(const Query& q, std::vector<DbItem>* out) {
    if (p_->db == nullptr) {
        return Status::Error("database not open");
    }
    if (out == nullptr) {
        return Status::Error("out is null");
    }
    out->clear();

    int limit = q.limit;
    if (limit < 1) limit = 1;
    if (limit > 1000) limit = 1000;

    const std::string sql = std::string("SELECT ") + kItemColumns + R"SQL( FROM items WHERE
  (? = 'all' OR ? = '' OR site || '/' || channel = ?)
  AND (? = '' OR instr(',' || COALESCE(tags, '') || ',', ',' || ? || ',') > 0)
  AND (? = '' OR published_at >= ?)
  AND (? = 0 OR state = 0)
  ORDER BY published_at DESC, id DESC LIMIT ?
)SQL";
    Stmt stmt;
    Status st = stmt.prepare(p_->db, sql.c_str());
    if (!st) return st;
    st = stmt.bind_all(q.rail, q.rail, q.rail, q.tag_rail, q.tag_rail, q.since_ymd, q.since_ymd, q.only_unread ? 1 : 0,
                       limit);
    if (!st) return st;

    int rc = ::sqlite3_step(stmt.get());
    while (rc == SQLITE_ROW) {
        DbItem item;
        fill_item(stmt.get(), &item);
        out->push_back(item);
        rc = ::sqlite3_step(stmt.get());
    }
    if (rc != SQLITE_DONE) {
        return Status::Error(::sqlite3_errmsg(p_->db));
    }
    return Status::Ok();
}

Status Db::get(long long id, DbItem* out) {
    if (p_->db == nullptr) {
        return Status::Error("database not open");
    }
    if (out == nullptr) {
        return Status::Error("out is null");
    }
    *out = DbItem();

    const std::string sql = std::string("SELECT ") + kItemColumns + " FROM items WHERE id = ?";
    Stmt stmt;
    Status st = stmt.prepare(p_->db, sql.c_str());
    if (!st) return st;
    st = stmt.bind_int64(1, static_cast<sqlite_int64>(id));
    if (!st) return st;

    int rc = ::sqlite3_step(stmt.get());
    if (rc == SQLITE_ROW) {
        fill_item(stmt.get(), out);
        return Status::Ok();
    }
    if (rc == SQLITE_DONE) {
        return Status::Error("item not found");
    }
    return Status::Error(::sqlite3_errmsg(p_->db));
}

Status Db::stats(long long now, int* total, int* today_new, int* unread, int* due) {
    if (p_->db == nullptr) {
        return Status::Error("database not open");
    }

    std::string today = date::unix_to_ymd(now);
    const char* sql = R"SQL(
SELECT
  (SELECT COUNT(*) FROM items),
  (SELECT COUNT(*) FROM items WHERE first_seen = ?),
  (SELECT COUNT(*) FROM items WHERE state = ?),
  (SELECT COUNT(*) FROM items WHERE state = ? AND remind_at > 0 AND remind_at <= ?)
)SQL";

    Stmt stmt;
    Status st = stmt.prepare(p_->db, sql);
    if (!st) return st;

    st = stmt.bind_all(today, static_cast<int>(ItemState::New), static_cast<int>(ItemState::Snoozed),
                       static_cast<sqlite3_int64>(now));
    if (!st) return st;

    int rc = ::sqlite3_step(stmt.get());
    if (rc != SQLITE_ROW) {
        return Status::Error(::sqlite3_errmsg(p_->db));
    }
    if (total != nullptr) *total = ::sqlite3_column_int(stmt.get(), 0);
    if (today_new != nullptr) *today_new = ::sqlite3_column_int(stmt.get(), 1);
    if (unread != nullptr) *unread = ::sqlite3_column_int(stmt.get(), 2);
    if (due != nullptr) *due = ::sqlite3_column_int(stmt.get(), 3);

    return Status::Ok();
}

Status Db::set_state(long long id, ItemState st, long long remind_at) {
    if (p_->db == nullptr) {
        return Status::Error("database not open");
    }

    const char* const sql = "UPDATE items SET state = ?, remind_at = ?, snooze_count = snooze_count + ? WHERE id = ?";

    Stmt stmt;
    Status status = stmt.prepare(p_->db, sql);
    if (!status) return status;

    status = stmt.bind_all(static_cast<int>(st), static_cast<sqlite3_int64>(remind_at),
                           (st == ItemState::Snoozed ? 1 : 0), static_cast<sqlite3_int64>(id));
    if (!status) return status;

    int rc = ::sqlite3_step(stmt.get());
    if (rc != SQLITE_DONE) {
        return Status::Error(::sqlite3_errmsg(p_->db));
    }
    if (::sqlite3_changes(p_->db) == 0) {
        return Status::Error("item not found");
    }

    return Status::Ok();
}
Status Db::due_reminders(long long now, std::vector<DbItem>* out) {
    if (p_->db == nullptr) {
        return Status::Error("database not open");
    }
    if (out == nullptr) {
        return Status::Error("out is null");
    }
    out->clear();

    const std::string sql = std::string("SELECT ") + kItemColumns +
                            " FROM items WHERE state = ? AND remind_at > 0 AND remind_at <= ? ORDER BY remind_at ASC";

    Stmt stmt;
    Status st = stmt.prepare(p_->db, sql.c_str());
    if (!st) return st;

    st = stmt.bind_all(static_cast<int>(ItemState::Snoozed), static_cast<sqlite3_int64>(now));
    if (!st) return st;

    int rc = ::sqlite3_step(stmt.get());
    while (rc == SQLITE_ROW) {
        DbItem item;
        fill_item(stmt.get(), &item);
        out->push_back(item);
        rc = ::sqlite3_step(stmt.get());
    }
    if (rc != SQLITE_DONE) {
        return Status::Error(::sqlite3_errmsg(p_->db));
    }

    return Status::Ok();
}

Status Db::record_run(const RunRecord& r) {
    if (p_->db == nullptr) {
        return Status::Error("database not open");
    }

    const char* const sql = R"SQL(INSERT INTO crawl_runs
  (started_at, finished_at, site, channel, pages, parsed, added, ok, error)
  VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?))SQL";

    Stmt stmt;
    Status st = stmt.prepare(p_->db, sql);
    if (!st) return st;

    st = stmt.bind_all(r.started_at, r.finished_at, r.site, r.channel, r.pages, r.parsed, r.added, (r.ok ? 1 : 0),
                       r.error);
    if (!st) return st;

    int rc = ::sqlite3_step(stmt.get());
    if (rc != SQLITE_DONE) {
        return Status::Error(::sqlite3_errmsg(p_->db));
    }

    return Status::Ok();
}
Status Db::channel_fail(const std::string& key, const std::string& error) {
    if (p_->db == nullptr) {
        return Status::Error("database not open");
    }

    const char* const sql =
        R"SQL(INSERT INTO channel_state (channel_key, last_ok_at, fail_streak, last_error, watermark)
  VALUES (?, NULL, 1, ?, '') ON CONFLICT(channel_key) DO UPDATE SET
  fail_streak = channel_state.fail_streak + 1,
  last_error = excluded.last_error)SQL";

    Stmt stmt;
    Status st = stmt.prepare(p_->db, sql);
    if (!st) return st;

    st = stmt.bind_all(key, error);
    if (!st) return st;

    int rc = ::sqlite3_step(stmt.get());
    if (rc != SQLITE_DONE) {
        return Status::Error(::sqlite3_errmsg(p_->db));
    }

    return Status::Ok();
}

Status Db::pending_details(int limit, std::vector<DbItem>* out) {
    if (p_->db == nullptr) {
        return Status::Error("database not open");
    }
    if (out == nullptr) {
        return Status::Error("out is null");
    }
    out->clear();

    std::string sql = "SELECT " + std::string(kItemColumns) + R"SQL( FROM items
  WHERE detail_status = 0 OR (detail_status = 2 AND detail_tries < 3)
  ORDER BY published_at DESC
  LIMIT ?)SQL";

    if (limit < 1) limit = 1;
    if (limit > 200) limit = 200;

    Stmt stmt;
    Status st = stmt.prepare(p_->db, sql.c_str());
    if (!st) return st;

    st = stmt.bind_all(limit);
    if (!st) return st;

    int rc = ::sqlite3_step(stmt.get());
    while (rc == SQLITE_ROW) {
        DbItem item;
        fill_item(stmt.get(), &item);
        out->push_back(item);
        rc = ::sqlite3_step(stmt.get());
    }
    if (rc != SQLITE_DONE) {
        return Status::Error(::sqlite3_errmsg(p_->db));
    }

    return Status::Ok();
}

Status Db::count_pending(int* n) {
    if (p_->db == nullptr) {
        return Status::Error("database not open");
    }
    if (n == nullptr) {
        return Status::Error("n is null");
    }

    const char* const sql =
        "SELECT COUNT(*) FROM items WHERE detail_status = 0 OR (detail_status = 2 AND detail_tries < 3)";

    Stmt stmt;
    Status st = stmt.prepare(p_->db, sql);
    if (!st) return st;

    int rc = ::sqlite3_step(stmt.get());
    if (rc == SQLITE_ROW) {
        *n = static_cast<int>(sqlite3_column_int64(stmt.get(), 0));
    } else {
        return Status::Error(::sqlite3_errmsg(p_->db));
    }
    return Status::Ok();
}

Status Db::channel_ok(const std::string& key, const std::string& watermark) {
    if (p_->db == nullptr) {
        return Status::Error("database not open");
    }

    const char* const sql = R"SQL(INSERT INTO channel_state
  (channel_key, last_ok_at, fail_streak, last_error, watermark) VALUES (?, ?, 0, '', ?)
  ON CONFLICT(channel_key) DO UPDATE SET last_ok_at = excluded.last_ok_at, fail_streak = 0,
  watermark = CASE WHEN excluded.watermark = '' THEN channel_state.watermark ELSE excluded.watermark END)SQL";

    Stmt stmt;
    Status st = stmt.prepare(p_->db, sql);
    if (!st) return st;

    st = stmt.bind_all(key, date::now_string(true), watermark);
    if (!st) return st;

    int rc = ::sqlite3_step(stmt.get());
    if (rc != SQLITE_DONE) {
        return Status::Error(::sqlite3_errmsg(p_->db));
    }
    return Status::Ok();
}

Status Db::save_detail(long long id, const std::string& summary, const Card& card, bool has_attachment, int status) {
    if (p_->db == nullptr) {
        return Status::Error("database not open");
    }
    if (status != 1 && status != 2 && status != 3) {
        return Status::Error("invalid detail status");
    }

    long long now = date::now_unix();

    const char* sql = (status == 2) ? R"SQL(UPDATE items SET detail_status = 2, detail_tries = detail_tries + 1,
  detail_at = ? WHERE id = ?)SQL"
                                    : R"SQL(UPDATE items SET summary = ?, card_time = ?, card_place = ?,
  card_host = ?, card_deadline = ?, tags = ?, card_source = ?, card_confidence = ?, has_attachment = ?,
  detail_status = ?, detail_tries = 0, detail_at = ? WHERE id = ?)SQL";

    Stmt stmt;
    Status st = stmt.prepare(p_->db, sql);
    if (!st) return st;

    if (status == 2) {
        st = stmt.bind_all(static_cast<sqlite3_int64>(now), static_cast<sqlite3_int64>(id));
    } else {
        st = stmt.bind_all(summary, card.time, card.place, card.host, card.deadline, join_tags(card.tags), card.source,
                           card.confidence, (has_attachment ? 1 : 0), status, static_cast<sqlite3_int64>(now),
                           static_cast<sqlite3_int64>(id));
    }
    if (!st) return st;

    int rc = ::sqlite3_step(stmt.get());
    if (rc != SQLITE_DONE) {
        return Status::Error(::sqlite3_errmsg(p_->db));
    }
    if (::sqlite3_changes(p_->db) == 0) {
        return Status::Error("item not found");
    }
    return Status::Ok();
}

}  // namespace db
}  // namespace nc
