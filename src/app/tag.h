#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "app/config.h"

namespace nc {
namespace tag {

void classify(const std::string& title, const std::string& text, const std::vector<config::TagRule>& rules,
              int threshold, std::vector<std::string>* out);

}  // namespace tag
}  // namespace nc

/*
### classify
classify(title, text, cfg.tags, cfg.tag_threshold, &tags);
标题命中一个关键词加三分，正文命中一个关键词加一分


*/
