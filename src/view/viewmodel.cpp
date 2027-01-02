
#include "view/viewmodel.h"

#include <algorithm>
#include <map>

#include "util/date.h"

namespace nc {
namespace view {

namespace {

inline bool is_all(const std::string& s) { return s.empty() || s == "all"; }

inline std::string rail_key(const DbItem& item) { return item.raw.site + "/" + item.raw.channel; }

bool match_tag(const DbItem& item, const std::string& tag) {
    if (is_all(tag)) return true;
    for (const auto& t : item.card.tags) {
        if (t == tag) return true;
    }
    return false;
}

int year_of(const std::string& ymd) {
    if (ymd.size() < 4) return 0;
    for (std::size_t i = 0; i < 4; ++i) {
        if (ymd[i] < '0' || ymd[i] > '9') return 0;
    }
    return (ymd[0] - '0') * 1000 + (ymd[1] - '0') * 100 + (ymd[2] - '0') * 10 + (ymd[3] - '0');
}

bool calculate_day_left(const DbItem& item, int fallback_year, long long today_unix, int* day_left) {
    if (item.card.deadline.empty() || today_unix <= 0) {
        return false;
    }

    int year_hint = year_of(item.raw.date);
    if (year_hint == 0) year_hint = fallback_year;

    std::string deadline_ymd;
    if (!date::parse_loose_ymd(item.card.deadline, year_hint, deadline_ymd)) {
        return false;
    }

    // 计算剩余天数
    long long deadline_unix = date::ymd_to_unix(deadline_ymd);
    if (deadline_unix <= 0) return false;
    *day_left = static_cast<int>((deadline_unix - today_unix) / (24 * 3600));
    return true;
}

bool cmp_view_item(const ViewItem& a, const ViewItem& b) {
    if (a.reminder_due != b.reminder_due) {
        return a.reminder_due;
    }
    if (a.item.raw.date != b.item.raw.date) {
        return a.item.raw.date > b.item.raw.date;
    }
    return a.item.id > b.item.id;
}

}  // namespace

ViewModel build_view(const std::vector<DbItem>& items, const std::string& rail, const std::string& tag, long long now,
                     const config::Config& cfg) {
    ViewModel view_model;

    const std::string selected_rail = is_all(rail) ? "all" : rail;
    const std::string selected_tag = is_all(tag) ? "all" : tag;
    view_model.rail = selected_rail;
    view_model.tag = selected_tag;

    std::string today = date::unix_to_ymd(now);
    int fallback_year = year_of(today);
    long long today_unix = date::ymd_to_unix(today);

    // rails 先按主题过滤，再统计栏目
    std::map<std::string, int> rail_counts;
    int tag_total = 0;

    for (const auto& item : items) {
        if (!match_tag(item, selected_tag)) {
            continue;
        }
        ++tag_total;
        ++rail_counts[rail_key(item)];
    }

    view_model.rails.push_back(std::make_pair(std::string("all"), tag_total));

    for (const auto& site : cfg.sites) {
        for (const auto& channel : site.channels) {
            std::string key = site.key + "/" + channel.key;
            int count = 0;

            auto it = rail_counts.find(key);
            if (it != rail_counts.end()) {
                count = it->second;
            }

            view_model.rails.push_back(std::make_pair(key, count));
        }
    }

    // tag_rails 先按栏目过滤，再统计主题
    std::map<std::string, int> tag_counts;
    int rail_total = 0;

    for (const auto& item : items) {
        if (selected_rail != "all" && rail_key(item) != selected_rail) {
            continue;
        }
        ++rail_total;
        for (const auto& tag : item.card.tags) {
            ++tag_counts[tag];
        }
    }

    view_model.tag_rails.push_back(std::make_pair(std::string("all"), rail_total));

    for (const auto& tag : cfg.tags) {
        const std::string& key = tag.key;
        int count = 0;

        auto it = tag_counts.find(key);
        if (it != tag_counts.end()) {
            count = it->second;
        }

        view_model.tag_rails.push_back(std::make_pair(key, count));
    }

    // 条目同时按栏目和主题过滤
    for (const auto& item : items) {
        if (selected_rail != "all" && rail_key(item) != selected_rail) {
            continue;
        }
        if (!match_tag(item, selected_tag)) {
            continue;
        }

        ViewItem view_item;
        view_item.item = item;
        view_item.is_new = (!today.empty() && item.first_seen == today);
        view_item.reminder_due = (item.state == ItemState::Snoozed && item.remind_at > 0 && item.remind_at <= now);

        view_item.deadline_known = calculate_day_left(item, fallback_year, today_unix, &view_item.days_left);

        view_model.items.push_back(view_item);
    }

    std::sort(view_model.items.begin(), view_model.items.end(), cmp_view_item);

    return view_model;
}

}  // namespace view
}  // namespace nc
