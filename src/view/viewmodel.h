/*
处理 ViewModel、ViewItem 等要传给前端的数据模型
*/
#pragma once

#include <string>
#include <vector>

#include "app/config.h"
#include "model/types.h"

namespace nc {
namespace view {

ViewModel build_view(const std::vector<DbItem>& items, const std::string& rail, const std::string& tag, long long now,
                     const config::Config& cfg);

}
}  // namespace nc
