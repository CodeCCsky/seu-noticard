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

}  // namespace

DetailResult process_detail(const RawItem& item, const std::string& html, const config::Config& cfg,
                            const config::ChannelConfig& channel) {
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

}  // namespace crawl
}  // namespace nc
