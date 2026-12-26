#include "app/tag.h"

#include <cstddef>
#include <string>
#include <vector>
#include <algorithm>

namespace nc {
namespace tag {

namespace {

struct Hit {
    std::string key;
    int score;
};

}  // namespace

void classify(const std::string& title, const std::string& text, const std::vector<config::TagRule>& rules,
              int threshold, std::vector<std::string>* out) {
    if (out == nullptr) {
        return;
    }
    out->clear();

    std::vector<Hit> hits;
    for (std::size_t i = 0; i < rules.size(); i++) {
        int score = 0;
        for (std::size_t j = 0; j < rules[i].keywords.size(); j++) {
            const std::string& keyword = rules[i].keywords[j];
            if (keyword.empty()) {
                continue;
            }
            if (title.find(keyword) != std::string::npos) {
                score += 3;
            }
            if (text.find(keyword) != std::string::npos) {
                score += 1;
            }
        }
        if (score > 0 && score >= threshold) {
            Hit h;
            h.key = rules[i].key;
            h.score = score;
            hits.push_back(h);
        }
    }

    // 保证 score 相等时前后顺序不变，毕竟谁也不知道实际要用的时候会不会遇到一些神奇的需求......
    std::stable_sort(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) { return a.score > b.score; });

    // 只取 top-3
    for (std::size_t i = 0; i < hits.size() && i < 3; i++) {
        out->push_back(hits[i].key);
    }
    if (out->empty()) {
        out->push_back("other");
    }
}

}  // namespace tag
}  // namespace nc
