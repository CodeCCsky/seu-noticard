/*
临时版，等组员写完后替换
*/

#include "util/date.h"

#include <cstddef>
#include <cstdio>
#include <string>

namespace nc {
namespace date {

namespace {

bool is_digit(char c) { return c >= '0' && c <= '9'; }

int days_in_month(int year, int month) {
    static const int days_per_month[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12) {
        return 0;
    }
    if (month == 2 && ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0)) {
        return 29;
    }
    return days_per_month[month - 1];
}

}  // namespace

bool parse_loose_ymd(const std::string& s, int year_hint, std::string& out_ymd, bool time_fmt) {
    out_ymd.clear();
    (void)year_hint;
    (void)time_fmt;
    // 临时版，只能处理带年份的完整日期，YYYY-MM-DD / YYYY/MM/DD / YYYY.MM.DD / YYYY年M月D日
    for (std::size_t i = 0; i + 5 < s.size(); ++i) {
        if (i > 0 && is_digit(s[i - 1])) {
            continue;
        }
        std::size_t p = i;
        int year = 0;
        while (p < s.size() && p - i < 4 && is_digit(s[p])) {
            year = year * 10 + (s[p] - '0');
            ++p;
        }
        if (p - i != 4 || p >= s.size()) {
            continue;
        }
        char sep1 = s[p];
        if (sep1 != '-' && sep1 != '/' && sep1 != '.' && sep1 != '年') {
            continue;
        }
        ++p;

        std::size_t month_begin = p;
        int month = 0;
        while (p < s.size() && p - month_begin < 2 && is_digit(s[p])) {
            month = month * 10 + (s[p] - '0');
            ++p;
        }
        if (p == month_begin || p >= s.size()) {
            continue;
        }
        char sep2 = s[p];
        if (sep2 != '-' && sep2 != '/' && sep2 != '.' && sep2 != '月') {
            continue;
        }
        ++p;

        std::size_t day_begin = p;
        int day = 0;
        while (p < s.size() && p - day_begin < 2 && is_digit(s[p])) {
            day = day * 10 + (s[p] - '0');
            ++p;
        }
        if (p == day_begin) {
            continue;
        }
        if (month < 1 || month > 12 || day < 1 || day > days_in_month(year, month)) {
            continue;
        }

        char buf[16];
        std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", year, month, day);
        out_ymd = buf;
        return true;
    }
    return false;
}

}  // namespace date
}  // namespace nc
