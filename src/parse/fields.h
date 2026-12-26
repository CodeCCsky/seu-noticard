/*

*/
#pragma once
#include <cstddef>
#include <string>
#include <map>
#include <vector>

#include "model/types.h"

namespace nc {
namespace fields {

Card extract(const std::string& title, const std::string& text, const std::map<std::string, std::vector<std::string>>& aliases);


}
}

/*
### extract 语义
从标题和正文抽 time、place、host、deadline
aliases 字段名->别名列表

*/
