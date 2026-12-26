#include "parse/fields.h"

#include <cstddef>
#include <string>
#include <map>
#include <vector>
#include <cstring>
#include <algorithm>
#include <cctype>

#include "model/types.h"
#include "util/text.h"

namespace nc {
namespace fields {

namespace {

bool end_with(const std::string& s, std::size_t end, const char* t) {
    std::size_t len = std::strlen(t);
    return end >= len && s.compare(end - len, len, t) == 0;  // utf-8 中一个中文字符可能3、4个字节，不能直接 s[...] == t
}

bool is_boundary_before(const std::string& s, std::size_t pos) {
    if (pos == 0) {
        return true;
    }

    unsigned char c = static_cast<unsigned char>(s[pos - 1]);
    if (std::isspace(c) || c == ';' || c == '(' || c == ')' || c == '[' || c == ']') {
        return true;
    }

    const char* const full[] = {"、", "，", "。", "；", "（", "）", "【", "】"};
    for (const auto& item : full) {
        if (end_with(s, pos, item)) {
            return true;
        }
    }
    return false;
}

struct Label {
    std::size_t pos;          // 标签在行内的起点
    std::size_t value_begin;  // 冒号后的第一条
    std::string field;
};

using AliasMap = std::map<std::string, std::vector<std::string>>;

std::size_t colon_length_at(const std::string& line, std::size_t pos) {
    if (pos < line.size() && line[pos] == ':') {
        return 1;
    }

    const char* full = "：";
    std::size_t len = std::strlen(full);
    if (line.compare(pos, len, full) == 0) {
        return len;
    }

    return 0;
}

std::vector<Label> find_labels(const std::string& line, const AliasMap& aliases) {
    std::vector<Label> labels;

    for (std::size_t pos = 0; pos < line.size(); pos++) {
        if (!is_boundary_before(line, pos)) {
            continue;
        }

        for (const auto& al : aliases) {
            const std::vector<std::string>& list = al.second;
            for (const auto& alias : list) {
                if (alias.empty()) {
                    continue;
                }
                if (line.compare(pos, alias.size(), alias) != 0) {
                    continue;
                }

                std::size_t k = pos + alias.size();
                // 一定要记得，中文字符不能直接 line[k] 按 char 比较，这个 bug 找了我好一会.....
                std::size_t colon_len = colon_length_at(line, k);
                if (colon_len == 0) {
                    continue;
                }

                Label label;
                label.pos = pos;
                label.value_begin = k + colon_len;
                label.field = al.first;
                labels.push_back(label);
                break;
            }
        }
    }
    return labels;
}

std::string* field_target(Card& card, const std::string& field) {
    if (field == "time") {
        return &card.time;
    }
    if (field == "place") {
        return &card.place;
    }
    if (field == "host") {
        return &card.host;
    }
    if (field == "deadline") {
        return &card.deadline;
    }
    return nullptr;
}

void extract_from_source(const std::string& source, bool allow_next_line, const AliasMap& aliases, Card* card) {
    std::vector<std::string> lines;
    std::size_t start = 0;
    while (start <= source.size()) {
        std::size_t end = source.find('\n', start);
        if (end == std::string::npos) {
            lines.push_back(source.substr(start));
            break;
        }
        lines.push_back(source.substr(start, end - start));
        start = end + 1;
    }

    for (std::size_t i = 0; i < lines.size(); i++) {
        std::vector<Label> labels = find_labels(lines[i], aliases);

        for (std::size_t k = 0; k < labels.size(); k++) {
            const Label& label = labels[k];
            std::string* dst = field_target(*card, label.field);
            if (dst == nullptr || !dst->empty()) {
                continue;
            }

            // 当前值到同一行下一个标签
            std::size_t end = (k + 1 < labels.size()) ? labels[k + 1].pos : lines[i].size();
            std::string value;
            if (end > label.value_begin) {
                value = text::trim(lines[i].substr(label.value_begin, end - label.value_begin));
            }

            // 同一行没有值，跳到下一非空行
            if (value.empty() && allow_next_line) {
                for (std::size_t j = i + 1; j < lines.size(); j++) {
                    std::string next = text::trim(lines[j]);
                    if (next.empty()) {
                        continue;
                    }
                    if (find_labels(next, aliases).empty()) {
                        value = next;
                    }
                    break;
                }
            }

            if (!value.empty()) {
                *dst = value;
            }
        }
    }
}

}  // namespace

Card extract(const std::string& title, const std::string& text, const AliasMap& aliases) {
    Card card;

    // 优先正文，标题只尝试补充空字段
    extract_from_source(text, true, aliases, &card);
    extract_from_source(title, false, aliases, &card);

    int hit_count = 0;
    if (!card.time.empty()) hit_count++;
    if (!card.place.empty()) hit_count++;
    if (!card.host.empty()) hit_count++;
    if (!card.deadline.empty()) hit_count++;
    card.confidence = hit_count * 25;  // 非常简单粗暴的 confidence 计算，但为什么不呢 ¯\_(ツ)_/¯

    return card;
}

}  // namespace fields
}  // namespace nc
