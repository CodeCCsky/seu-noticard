/*
处理 ViewModel、ViewItem 的 json 化
*/

#pragma once

#include "app/config.h"
#include "model/types.h"
#include "proto/json.h"

namespace nc {
namespace view {

Json to_json(const ViewModel& vm, const config::Config& cfg);
Json item_to_json(const ViewItem& vi, const config::Config& cfg);

}  // namespace view
}  // namespace nc
