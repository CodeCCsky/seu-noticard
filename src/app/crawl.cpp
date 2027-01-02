#include "app/crawl.h"

#include <cstddef>
#include <string>
#include <vector>
#include <cstring>

#include "app/config.h"
#include "parse/fields.h"
#include "app/tag.h"
#include "util/text.h"
#include "parse/html.h"
#include "util/date.h"
#include "parse/list.h"

namespace nc {
namespace crawl {

namespace {

bool is_attachment_href(const std::string& href) {
    std::string s = text::lower_ascii(href);

    const std::size_t end = s.find_first_of("?#");
    if (end != std::string::npos) {
        s = s.substr(0, end);
    }

    // 常见的附件的文件扩展名，绝大部分情况下也不会出现这以外的扩展名，应该够用了
    static const char* const kExtensions[] = {".pdf", ".doc",  ".docx", ".xls", ".xlsx",
                                              ".ppt", ".pptx", ".zip",  ".rar", ".7z"};

    for (const auto& ext : kExtensions) {
        if (s.size() >= strlen(ext) && s.compare(s.size() - strlen(ext), strlen(ext), ext) == 0) {
            return true;
        }
    }
    return false;
}

inline bool contains_pdf_player(const std::string& article) {
    return text::lower_ascii(article).find("pdfsrc") != std::string::npos;
}

bool is_attachment_only(const std::string& body, const std::vector<parse::Anchor>& anchors) {
    std::string rest = body;

    for (const auto& anchor : anchors) {
        if (!is_attachment_href(anchor.href)) {
            continue;
        }

        // find_anchors 不会解实体，需要先解实体再比较
        const std::string label = text::decode_entities(anchor.text);
        if (label.empty()) {
            continue;
        }

        const std::size_t pos = rest.find(label);
        if (pos != std::string::npos) {
            rest.erase(pos, label.size());
        }
    }

    return text::trim(rest).empty();
}

bool is_external_url(const std::string& url, const std::string& host) {
    // 判断是不是外链
    if (url.size() < host.size()) return true;
    if (url.compare(0, host.size(), host) != 0) return true;
    if (url.size() == host.size()) return false;
    return url[host.size()] != '/' && url[host.size()] != '?' && url[host.size()] != '#';
}

}  // namespace

DetailResult process_detail(const RawItem& item, const std::string& html, const config::Config& cfg,
                            const config::ChannelConfig& channel) {
    // 	根据详情页 HTML 生成摘要、字段、标签、附件标记
    DetailResult result;

    const std::string article = parse::extract_article(html, channel.content_class);

    if (article.empty()) return result;  // status 默认为 2，可以不做处理直接 return

    const std::vector<parse::Anchor> anchors = parse::find_anchors(article);

    for (const auto& anchor : anchors) {
        if (is_attachment_href(anchor.href)) {
            result.has_attachment = true;
            break;
        }
    }

    // 正文是内嵌 PDF，直接跳过
    if (contains_pdf_player(article)) {
        result.status = 3;
        result.has_attachment = true;
        return result;
    }
    const std::string body = text::trim(text::decode_entities(text::strip_tags(article)));
    // 正文只有附件链接，同上处理
    if (result.has_attachment && is_attachment_only(body, anchors)) {
        result.status = 3;
        return result;
    }

    result.status = 1;
    result.summary = text::truncate_utf8(body, 200);
    result.card = fields::extract(item.title, body, cfg.field_aliases);
    tag::classify(item.title, body, cfg.tags, cfg.tag_threshold, &result.card.tags);
    return result;
}

Status crawl_detail(const config::Config& cfg, db::Db& db, http::Http& http, const DbItem& item) {
    // 取一个条目对应的详情页，处理并写回数据库
    const config::SiteConfig* site_config_p = nullptr;
    const config::ChannelConfig* channel_config_p = nullptr;
    for (const auto& site : cfg.sites) {
        if (item.raw.site == site.key) {
            site_config_p = &site;
            for (const auto& channel : site.channels) {
                if (item.raw.channel == channel.key) {
                    channel_config_p = &channel;
                    break;
                }
            }
            break;
        }
    }
    if (site_config_p == nullptr || channel_config_p == nullptr) {
        return Status::Error("未知站点");
    }
    if (is_external_url(item.raw.url, site_config_p->host)) {
        return db.save_detail(item.id, "", Card(), false, 3);
    }

    http::HttpResult res = http.get(item.raw.url);
    // 请求失败等，标记重试
    if (!res.ok || res.status != 200) {
        return db.save_detail(item.id, "", Card(), false, 2);
    }

    if (text::lower_ascii(res.content_type).find("application/pdf") != std::string::npos) {
        return db.save_detail(item.id, "", Card(), true, 3);
    }

    DetailResult detail = process_detail(item.raw, res.body, cfg, *channel_config_p);
    return db.save_detail(item.id, detail.summary, detail.card, detail.has_attachment, detail.status);
}

Status crawl_pending_details(const config::Config& cfg, db::Db& db, http::Http& http, int* processed) {
    // 取一批待抓详情，逐个调用 crawl_detail
    std::vector<DbItem> items;
    Status st = db.pending_details(cfg.detail_limit, &items);
    if (!st) return st;

    int count = 0;
    for (std::size_t i = 0; i < items.size(); i++) {
        st = crawl_detail(cfg, db, http, items[i]);
        if (!st) return st;
        count++;
    }

    if (processed != nullptr) {
        *processed = count;
    }
    return Status::Ok();
}

Status save_list_items(const config::SiteConfig& site, const config::ChannelConfig& channel, db::Db& db,
                       const std::vector<RawItem>& items, int* added) {
    // 过滤列表条目并 upsert 入库
    int added_count = 0;

    for (auto item : items) {  // 这里需要使用副本
        item.site = site.key;
        item.channel = channel.key;

        if (is_external_url(item.url, site.host) && !channel.allow_external) {
            continue;
        }
        const std::string normalized = parse::normalize_url(item.url);
        if (normalized.empty()) {
            continue;
        }
        const std::string item_key = site.key + "|" + channel.key + "|" + normalized;

        bool was_added = false;
        Status st = db.upsert(item_key, item, Card(), &was_added, nullptr);
        if (!st) {
            return st;
        }
        if (was_added) {
            added_count++;
        }
    }

    if (added != nullptr) *added = added_count;
    return Status::Ok();
}

Status crawl_lists(const config::Config& cfg, db::Db& db, http::Http& http, ListStats* stats) {
    ListStats local_stats;

    const std::string today = date::now_string(false);
    int year_hint = 0;
    if (today.size() >= 4) {
        year_hint = (today[0] - '0') * 1000 + (today[1] - '0') * 100 + (today[2] - '0') * 10 + (today[3] - '0');
    }

    for (const auto& site : cfg.sites) {
        for (const auto& channel : site.channels) {
            if (!channel.enabled) {
                continue;
            }

            local_stats.channels++;

            const std::string channel_state_key = site.key + "/" + channel.key;

            db::RunRecord run;
            run.started_at = date::now_string(true);
            run.site = site.key;
            run.channel = channel.key;

            const std::string list_url = parse::absolutize_url(site.host, channel.url);

            if (list_url.empty()) {
                run.ok = false;
                run.error = "栏目 URL 无法补全";
                run.finished_at = date::now_string(true);
                local_stats.failed++;
                local_stats.last_error = run.error;

                Status st = db.channel_fail(channel_state_key, run.error);
                if (!st) return st;
                st = db.record_run(run);
                if (!st) return st;
                continue;
            }

            http::HttpResult res = http.get(list_url);

            if (!res.ok || res.status != 200) {
                run.ok = false;
                run.error = res.error.empty() ? "HTTP " + std::to_string(res.status) : res.error;
                run.finished_at = date::now_string(true);
                local_stats.failed++;
                local_stats.last_error = run.error;

                Status st = db.channel_fail(channel_state_key, run.error);
                if (!st) return st;
                st = db.record_run(run);
                if (!st) return st;
                continue;
            }

            const std::string base_url = res.final_url.empty() ? list_url : res.final_url;

            parse::ListHints hints;
            hints.item_class = channel.item_class;
            hints.date_class = channel.date_class;
            hints.year_hint = year_hint;

            parse::ParseResult parsed = parse::parse_list(res.body, base_url, hints, site.key, channel.key);

            if (parsed.items.empty()) {
                run.ok = false;
                run.error = parsed.error.empty() ? "解析出 0 条：页面结构可能已变化" : parsed.error;
                run.pages = 1;
                run.finished_at = date::now_string(true);
                local_stats.failed++;
                local_stats.last_error = run.error;

                Status st = db.channel_fail(channel_state_key, run.error);
                if (!st) return st;
                st = db.record_run(run);
                if (!st) return st;
                continue;
            }

            int added = 0;
            Status st = save_list_items(site, channel, db, parsed.items, &added);
            if (!st) return st;

            run.pages = 1;
            run.parsed = static_cast<int>(parsed.items.size());
            run.added = added;
            run.ok = true;
            run.finished_at = date::now_string(true);

            // 此处 watermark 暂时传空，表示沿用旧值
            st = db.channel_ok(channel_state_key, "");
            if (!st) return st;
            st = db.record_run(run);
            if (!st) return st;

            local_stats.ok++;
            local_stats.parsed += run.parsed;
            local_stats.added += run.added;
        }
    }

    if (stats != nullptr) {
        *stats = local_stats;
    }
    return Status::Ok();
}

}  // namespace crawl
}  // namespace nc
