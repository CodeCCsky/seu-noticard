
#include "parse/html.h"

#include <cstddef>
#include <string>
#include <vector>

#include "util/html_scan.h"
#include "util/text.h"

namespace nc {
namespace parse {

namespace {

struct Tag {
    std::size_t begin = 0;  // '<' 位置
    std::size_t end = 0;    // '>' 位置
    std::string name;       // 标签名，不带 /
    bool closing = false;   // 是不是 </...>
};

std::string find_attr(const std::string& s, std::size_t begin, std::size_t end, const std::string& name) {
    std::size_t i = begin;
    while (i < end) {
        while (i < end && (scan::is_space(s[i]) || s[i] == '/')) {  // 跳过空白
            i++;
        }

        // 获得 name
        std::size_t name_begin = i;
        while (i < end && !scan::is_space(s[i]) && s[i] != '=' && s[i] != '/') {
            i++;
        }
        std::string attr_name = s.substr(name_begin, i - name_begin);

        // 找属性值
        while (i < end && scan::is_space(s[i])) {
            i++;
        }
        if (i >= end || s[i] != '=') {
            continue;  // 跳过没有值的属性，如 disabled、download
            // 测试 fixtures 里正好都没有这种情况，所以第一遍看的时候都没发现这个问题...
        }
        i++;  // 跳过 '='
        while (i < end && scan::is_space(s[i])) {
            i++;
        }
        if (i >= end) {
            break;
        }
        char quote = s[i];
        if (quote != '"' && quote != '\'') {
            while (i < end && !scan::is_space(s[i])) {
                i++;
            }
            continue;  // 抛弃不带引号的值
        }
        i++;  // 跳过开头引号

        // 属性值
        std::size_t value_begin = i;
        while (i < end && s[i] != quote) {
            i++;
        }

        if (text::lower_ascii(attr_name) == name) {
            return s.substr(value_begin, i - value_begin);
        }
        i++;  // 跳过结尾引号
    }
    return std::string();
}

bool split_url(const std::string& url, std::string* scheme, std::string* authority, std::string* path) {
    // 拆 url，不是 http/https 就返回 false
    std::size_t sep_pos = url.find("://");
    if (sep_pos == std::string::npos) {
        return false;
    }
    std::string sch = text::lower_ascii(url.substr(0, sep_pos));
    if (sch != "http" && sch != "https") {
        return false;
    }
    std::size_t begin_pos = sep_pos + 3;
    std::size_t end_pos = url.find_first_of("/?#", begin_pos);
    if (end_pos == std::string::npos) {
        end_pos = url.size();
    }
    *scheme = sch;
    *authority = url.substr(begin_pos, end_pos - begin_pos);
    *path = url.substr(end_pos);  // 没有路径时为空串
    return true;
}

std::string remove_dot_segments(const std::string& path) {
    // 消除 url 里的 . 和 .. ，结果以 / 开头
    // 用栈模拟即可
    std::vector<std::string> parts;
    for (std::size_t i = 0; i < path.size();) {
        std::size_t next = path.find('/', i);
        if (next == std::string::npos) {
            next = path.size();
        }
        std::string seg = path.substr(i, next - i);
        if (seg == "..") {
            if (!parts.empty()) {
                parts.pop_back();
            }
        } else if (!seg.empty() && seg != ".") {
            parts.push_back(seg);
        }
        i = next + 1;
    }

    std::string out;
    for (auto seg : parts) {
        out += '/';
        out += seg;
    }
    // 以 "/"、"/." 或 "/.." 结尾的，结尾要保留 /
    std::size_t last_slash_pos = path.rfind('/');
    std::string tail = (last_slash_pos == std::string::npos) ? path : path.substr(last_slash_pos + 1);
    if (tail.empty() || tail == "." || tail == "..") {
        out += "/";
    }
    return out.empty() ? "/" : out;
}

bool next_tag(const std::string& html, std::size_t from, Tag* out) {
    std::size_t i = from;
    while (i < html.size()) {
        std::size_t lt_pos = html.find('<', i);
        if (lt_pos == std::string::npos) {
            return false;
        }
        if (html.compare(lt_pos, 4, "<!--") == 0) {  // 忽略注释
            std::size_t comment_end = html.find("-->", lt_pos + 4);
            if (comment_end == std::string::npos) {
                comment_end = html.find("--!>", lt_pos + 4);
                if (comment_end == std::string::npos) {
                    return false;
                }
            }
            i = comment_end + 3;
            continue;
        }
        std::size_t gt_pos = scan::find_tag_end(html, lt_pos + 1);
        if (gt_pos == std::string::npos) {
            return false;
        }
        std::string raw = scan::tag_name(html, lt_pos + 1, gt_pos);
        if (raw.empty() || raw[0] == '!' || raw[0] == '?') {  // 忽略 <!DOCTYPE> <?xml?>
            i = gt_pos + 1;
            continue;
        }
        out->begin = lt_pos;
        out->end = gt_pos;
        out->closing = (raw[0] == '/');
        out->name = out->closing ? raw.substr(1) : raw;
        return true;
    }
    return false;
}

bool class_matches(const std::string& cls, const std::vector<std::string>& lower_hints) {
    // 类名匹配
    std::size_t i = 0;
    while (i < cls.size()) {
        while (i < cls.size() && scan::is_space(cls[i])) {
            i++;
        }
        std::size_t begin = i;
        while (i < cls.size() && !scan::is_space(cls[i])) {
            i++;
        }
        if (i > begin) {
            std::string token = text::lower_ascii(cls.substr(begin, i - begin));
            for (std::size_t j = 0; j < lower_hints.size(); j++) {
                if (token == lower_hints[j]) {
                    return true;
                }
            }
        }
    }
    return false;
}

}  // namespace

std::vector<Anchor> find_anchors(const std::string& html) {
    std::vector<Anchor> out;
    std::size_t i = 0;
    while (i < html.size()) {
        std::size_t pos = html.find('<', i);
        if (pos == std::string::npos) {
            break;
        }
        i = pos + 1;                   // 下次至少从 pos + 1 开始找
        if (pos + 2 >= html.size()) {  // 越界检查
            break;
        }
        char name = html[pos + 1];
        if (name != 'a' && name != 'A') {
            continue;
        }
        char next = html[pos + 2];
        if (!scan::is_space(next) && next != '>' && next != '/') {
            continue;  // 排除其他标签，只找 <a>、<a/>或<a href=...>
        }
        std::size_t tag_end_pos = scan::find_tag_end(html, pos + 2);
        if (tag_end_pos == std::string::npos) {
            break;
        }
        i = tag_end_pos + 1;

        std::string href = find_attr(html, pos + 2, tag_end_pos, "href");
        if (href.empty()) {
            continue;  // 跳过空链接
        }

        Anchor a;
        a.pos = pos;
        a.href = href;
        a.title_attr = find_attr(html, pos + 2, tag_end_pos, "title");

        std::size_t close_tag_pos = html.find("</a", tag_end_pos + 1);
        if (close_tag_pos == std::string::npos) {
            close_tag_pos = html.find("</A", tag_end_pos + 1);
        }
        if (close_tag_pos != std::string::npos) {
            std::string inner = html.substr(tag_end_pos + 1, close_tag_pos - tag_end_pos - 1);
            a.text = text::trim(text::strip_tags(inner));
        }

        out.push_back(a);
    }
    return out;
}

std::string absolutize_url(const std::string& base_url, const std::string& href) {
    std::size_t hash_pos = href.find('#');
    std::string h =
        (hash_pos == std::string::npos) ? href : href.substr(0, hash_pos);  // 切掉 # 后面的所有东西，都不需要
    if (h.empty()) {
        if (!href.empty()) {
            std::size_t base_hash_pos = base_url.find('#');
            return (base_hash_pos == std::string::npos) ? base_url : base_url.substr(0, base_hash_pos);
        }
        return std::string();
    }

    std::string scheme, authority, path;
    if (!split_url(base_url, &scheme, &authority, &path)) {
        return std::string();
    }

    // 自带协议的直接返回
    std::size_t colon_pos = h.find(':'), slash_pos = h.find('/');
    if (colon_pos != std::string::npos && (slash_pos == std::string::npos || colon_pos < slash_pos)) {
        std::string sch = text::lower_ascii(h.substr(0, colon_pos));
        if (sch == "http" || sch == "https") {
            return h;
        }
        return std::string();
    }

    // //host/path
    if (h.size() >= 2 && h[0] == '/' && h[1] == '/') {
        return scheme + ':' + h;
    }

    // /path
    if (h[0] == '/') {
        return scheme + "://" + authority + remove_dot_segments(h);
    }

    // ?query
    if (h[0] == '?') {
        return scheme + "://" + authority + remove_dot_segments(path + h);
    }

    // 没有 / 开头的 href，同 path 切换
    std::size_t last_slash_pos = path.rfind('/');
    std::string dir = (last_slash_pos == std::string::npos) ? "/" : path.substr(0, last_slash_pos + 1);
    return scheme + "://" + authority + remove_dot_segments(dir + h);
}

std::string normalize_url(const std::string& url) {
    std::string scheme, authority, path;
    if (!split_url(url, &scheme, &authority, &path)) {
        return std::string();
    }

    std::string host = text::lower_ascii(authority);

    // 找端口，是默认端口就去掉
    std::size_t colon_pos = host.rfind(':');
    if (colon_pos != std::string::npos) {
        std::string port = host.substr(colon_pos + 1);
        if ((scheme == "http" && port == "80") || (scheme == "https" && port == "443")) {
            host = host.substr(0, colon_pos);
        }
    }

    // 去 #fragment
    std::size_t hash_pos = path.find('#');
    if (hash_pos != std::string::npos) {
        path = path.substr(0, hash_pos);
    }

    return scheme + "://" + host + path;
}

std::vector<Block> find_blocks(const std::string& html, const std::vector<std::string>& class_hints) {
    std::vector<Block> out;
    if (class_hints.empty()) {
        return out;
    }
    std::vector<std::string> hints;
    for (auto class_hint : class_hints) {
        hints.push_back(text::lower_ascii(class_hint));
    }

    Tag open;
    std::size_t cursor = 0;
    while (next_tag(html, cursor, &open)) {
        cursor = open.end + 1;
        if (open.closing) {
            continue;
        }
        if (html[open.end - 1] == '/') {
            continue;  // 跳过自闭合标签，没有内部
        }
        std::string cls = find_attr(html, open.begin + 1, open.end, "class");
        if (!class_matches(cls, hints)) {
            continue;
        }

        int depth = 1;
        Tag t;
        bool closed = false;
        while (next_tag(html, cursor, &t)) {
            cursor = t.end + 1;
            if (t.name != open.name) {
                continue;
            }
            depth += t.closing ? -1 : 1;
            if (depth == 0) {  // depth = 0 说明找到了对应的闭合标签
                Block b;
                b.pos = open.end + 1;
                b.html = html.substr(open.end + 1, t.begin - open.end - 1);
                out.push_back(b);
                closed = true;
                break;
            }
        }
        if (!closed) {
            break;  // 找完了都没闭合，是不完整块，丢弃
        }
    }
    return out;
}

std::string extract_article(const std::string& html, const std::vector<std::string>& class_hints) {
    const std::vector<Block> blocks = find_blocks(html, class_hints);
    return blocks.empty() ? std::string() : blocks.front().html;
}

}  // namespace parse
}  // namespace nc
