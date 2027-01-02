#include "view/json_view.h"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace nc {
namespace view {

namespace {

const config::SiteConfig* find_site(const config::Config& cfg, const std::string& key) {
    for (const auto& site : cfg.sites) {
        if (site.key == key) {
            return &site;
        }
    }
    return nullptr;
}

const config::ChannelConfig* find_channel(const config::SiteConfig& site, const std::string& key) {
    for (const auto& channel : site.channels) {
        if (channel.key == key) {
            return &channel;
        }
    }
    return nullptr;
}

const config::TagRule* find_tag(const config::Config& cfg, const std::string& key) {
    for (const auto& tag : cfg.tags) {
        if (tag.key == key) {
            return &tag;
        }
    }
    return nullptr;
}

std::string site_name_of(const config::Config& cfg, const std::string& key) {
    const config::SiteConfig* site = find_site(cfg, key);
    if (site == nullptr || site->name.empty()) {
        return key;
    }
    return site->name;
}

std::string rail_name_of(const config::Config& cfg, const std::string& key) {
    if (key == "all") {
        return "全部";
    }

    const std::size_t slash = key.find('/');
    if (slash == std::string::npos) {
        return key;
    }

    const config::SiteConfig* site = find_site(cfg, key.substr(0, slash));
    if (site == nullptr) {
        return key;
    }

    const config::ChannelConfig* channel = find_channel(*site, key.substr(slash + 1));
    if (channel == nullptr) {
        return key;
    }

    std::string name = site->name.empty() ? site->key : site->name;
    name += "·";
    name += channel->name.empty() ? channel->key : channel->name;
    return name;
}

std::string tag_name_of(const config::Config& cfg, const std::string& key) {
    if (key == "all") {
        return "全部";
    }

    const config::TagRule* tag = find_tag(cfg, key);
    if (tag == nullptr || tag->name.empty()) {
        return key;
    }
    return tag->name;
}

Json rails_to_json(const std::vector<std::pair<std::string, int>>& rows, bool is_tag, const config::Config& cfg) {
    Json out = Json::array();

    for (const auto& row : rows) {
        Json r = Json::object();
        r.set("key", Json::str(row.first));
        r.set("name", Json::str(is_tag ? tag_name_of(cfg, row.first) : rail_name_of(cfg, row.first)));
        r.set("count", Json::num(static_cast<double>(row.second)));
        out.push(r);
    }
    return out;
}

}  // namespace

Json item_to_json(const ViewItem& vi, const config::Config& cfg) {
    // 单个条目
    Json out = Json::object();

    out.set("id", Json::num(static_cast<double>(vi.item.id)));
    out.set("title", Json::str(vi.item.raw.title));
    out.set("url", Json::str(vi.item.raw.url));
    out.set("site", Json::str(vi.item.raw.site));
    out.set("channel", Json::str(vi.item.raw.channel));
    out.set("site_name", Json::str(site_name_of(cfg, vi.item.raw.site)));
    out.set("published_at", Json::str(vi.item.raw.date));
    out.set("is_new", Json::boolean(vi.is_new));

    Json tags = Json::array();
    for (const auto& tag : vi.item.card.tags) {
        tags.push(Json::str(tag));
    }
    out.set("tags", tags);

    Json card = Json::object();
    card.set("time", Json::str(vi.item.card.time));
    card.set("place", Json::str(vi.item.card.place));
    card.set("host", Json::str(vi.item.card.host));
    card.set("deadline", Json::str(vi.item.card.deadline));
    out.set("card", card);

    out.set("confidence", Json::num(static_cast<double>(vi.item.card.confidence)));
    out.set("summary", Json::str(vi.item.summary));
    out.set("has_attachment", Json::boolean(vi.item.has_attachment));
    out.set("detail_status", Json::num(vi.item.detail_status));

    out.set("state", Json::num(static_cast<double>(static_cast<int>(vi.item.state))));
    out.set("remind_at", Json::num(static_cast<double>(vi.item.remind_at)));

    out.set("deadline_known", Json::boolean(vi.deadline_known));
    out.set("days_left", Json::num(vi.days_left));
    out.set("reminder_due", Json::boolean(vi.reminder_due));

    return out;
}

Json to_json(const ViewModel& vm, const config::Config& cfg) {
    // 整个页面
    Json out = Json::object();

    out.set("ok", Json::boolean(true));
    out.set("rail", Json::str(vm.rail));
    out.set("tag", Json::str(vm.tag));
    out.set("status", Json::str(vm.top_bar_status));
    out.set("crawling", Json::boolean(vm.crawling));
    out.set("pending_details", Json::num(vm.pending_details_count));
    out.set("next_crawl_at", Json::num(static_cast<double>(vm.next_crawl_at)));
    out.set("rails", rails_to_json(vm.rails, false, cfg));
    out.set("tag_rails", rails_to_json(vm.tag_rails, true, cfg));

    Json items = Json::array();
    for (const auto& vi : vm.items) {
        items.push(item_to_json(vi, cfg));
    }
    out.set("items", items);

    return out;
}


}  // namespace view
}  // namespace nc

// 写得我快死了，C++ 手写 json 还是太坐牢了
// 怀念 json.dumps(dict) 的日子...它甚至原生支持中文，因为 Python 原生字符串就按 Unicode 切...
