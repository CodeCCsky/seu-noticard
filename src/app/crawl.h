#pragma once

#include <cstddef>
#include <string>

#include "app/config.h"
#include "model/types.h"

namespace nc {
namespace crawl {

struct DetailResult {
    int status = 2;
    std::string summary;
    Card card;
    bool has_attachment = false;
};

DetailResult process_detail(const RawItem& item, const std::string& html, const config::Config& cfg,
                            const config::ChannelConfig& channel);

}  // namespace crawl
}  // namespace nc
