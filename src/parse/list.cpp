
#include <cstddef>
#include <string>
#include <vector>

#include "util/text.h"
#include "util/date.h"
#include "parse/list.h"
#include "parse/html.h"

namespace nc {
namespace parse {

namespace {

std::string block_date_text(const std::string& block_html, const std::vector<std::string>& date_class) {
    if (date_class.empty()) {
        return text::trim(text::strip_tags(block_html));
    }
    std::vector<Block> found = find_blocks(block_html, date_class);
    if (found.empty()) {
        return std::string();
    }
    return text::trim(text::strip_tags(found[0].html));
}

std::string anchor_window_text(const std::string& html, const std::vector<Anchor>& anchors, std::size_t i) {
    std::size_t begin = anchors[i].pos;
    std::size_t end = (i + 1 < anchors.size()) ? anchors[i + 1].pos : html.size();
    if (end - begin > 800) {  // 窗口上限 800
        end = begin + 800;
    }
    return text::trim(text::strip_tags(html.substr(begin, end - begin)));
}

}  // namespace

ParseResult parse_list(const std::string& html, const std::string& base_url, const ListHints& hints,
                       const std::string& site, const std::string& channel) {
    ParseResult result;

    std::vector<Block> blocks = find_blocks(html, hints.item_class);
    result.candidates = static_cast<int>(blocks.size());

    for (const auto& block : blocks) {
        std::vector<Anchor> anchors = find_anchors(block.html);
        if (anchors.empty()) {
            continue;
        }

        // 取第一个能补成 http/https 的链接
        std::size_t picked = 0;
        std::string url;
        for (; picked < anchors.size(); picked++) {
            url = absolutize_url(base_url, anchors[picked].href);
            if (!url.empty()) {
                break;
            }
        }
        if (url.empty()) {
            continue;
        }

        std::string ymd;
        if (!date::parse_loose_ymd(block_date_text(block.html, hints.date_class), hints.year_hint, ymd)) {
            continue;  // 没有可解析日期，丢弃
        }

        RawItem raw_item;
        raw_item.url = url;
        raw_item.title =
            anchors[picked].title_attr.empty() ? anchors[picked].text : text::trim(anchors[picked].title_attr);
        raw_item.date = ymd;
        raw_item.site = site;
        raw_item.channel = channel;
        result.items.push_back(raw_item);
    }

    if (!result.items.empty()) {
        result.strategy = "block";
        return result;
    }

    // 切 block 失败，退回到 anchor-window
    std::vector<Anchor> anchors = find_anchors(html);
    result.candidates = static_cast<int>(anchors.size());
    for (std::size_t i = 0; i < anchors.size(); i++) {
        std::string url = absolutize_url(base_url, anchors[i].href);
        if (url.empty()) {
            continue;
        }

        std::string ymd;
        if (!date::parse_loose_ymd(anchor_window_text(html, anchors, i), hints.year_hint, ymd)) {
            continue;  // 没有可解析日期，丢弃
        }

        RawItem raw_item;
        raw_item.url = url;
        raw_item.title = anchors[i].title_attr.empty() ? anchors[i].text : text::trim(anchors[i].title_attr);
        raw_item.date = ymd;
        raw_item.site = site;
        raw_item.channel = channel;
        result.items.push_back(raw_item);
    }

    if (result.items.empty()) {
        result.strategy = "none";
        result.error = "解析出 0 条：页面结构可能已发生变化";
    } else {
        result.strategy = "anchor-window";
    }
    return result;
}

}  // namespace parse
}  // namespace nc
