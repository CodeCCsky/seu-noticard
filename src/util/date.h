/*
非正式日期解析与格式化
默认本地时区
*/
#pragma once
#include <cstddef>
#include <string>

namespace nc {
namespace date {

long long now_unix();  // 当前 Unix 秒，全项目都从这里读时间

bool parse_loose_ymd(const std::string& s, int year_hint, std::string& out_ymd,
                     bool time_fmt = false);  // 解析时间字符串，返回是否成功，成功则以"YYYY-MM-DD"格式将结果写入
                                              // out_ymd. time_fmt = true 时按照"YYYY-MM-DD HH:MM:SS"尽力处理
long long ymd_to_unix(
    const std::string& ymd,
    bool time_fmt = false);  // "YYYY-MM-DD"转 Unix 秒，time_fmt = true 时按照"YYYY-MM-DD HH:MM:SS"精确格式处理
std::string unix_to_ymd(long long t,
                        bool time_fmt = false);  // Unix 秒转"YYYY-MM-DD", time_fmt = true 时返回"YYYY-MM-DD HH:MM:SS"
std::string now_string(
    bool time_fmt = false);  // 返回当前时间，格式"YYYY-MM-DD"(time_fmt = false)或"YYYY-MM-DD HH:MM:SS"(time_fmt = true)

}  // namespace date
}  // namespace nc

/*
### parse_loose_ymd 语义
处理如 2026-09-03 / 2026/09/03 / 2026.09.03 / 2026年9月3日 / [2026-09-03] / 09-03（补年，需要 year_hint）
这种格式的日期字符串，返回是否成功，并把结果写入 out_ymd（"YYYY-MM-DD"格式）

如果 time_fmt = true，则按照"YYYY-MM-DD HH:MM:SS"精确格式处理。提取方式为尽力提取，提取不出来的项置0处理
如 2026年09月3日 14:30，则对应精确提取为：2026-09-03 14:30:00
*/
