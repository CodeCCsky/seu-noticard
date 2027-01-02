#pragma once

#include <cstddef>
#include <string>

#include "app/config.h"
#include "model/types.h"
#include "net/http.h"
#include "store/db.h"

namespace nc {
namespace crawl {

struct DetailResult {
    int status = 2;
    std::string summary;
    Card card;
    bool has_attachment = false;
};

struct ListStats {
    int channels = 0;  // 尝试的启用栏目数
    int ok = 0;
    int failed = 0;
    int parsed = 0;  // parse_list 返回的条数
    int added = 0;   // upsert 新增的条数
    std::string last_error;
};

DetailResult process_detail(const RawItem& item, const std::string& html, const config::Config& cfg,
                            const config::ChannelConfig& channel);

Status crawl_detail(const config::Config& cfg, db::Db& db, http::Http& http, const DbItem& item);
Status crawl_pending_details(const config::Config& cfg, db::Db& db, http::Http& http, int* processed);

Status save_list_items(const config::SiteConfig& site, const config::ChannelConfig& channel, db::Db& db,
                       const std::vector<RawItem>& items, int* added);
Status crawl_lists(const config::Config& cfg, db::Db& db, http::Http& http, ListStats* stats);

}  // namespace crawl
}  // namespace nc
