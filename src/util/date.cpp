/*
临时版，等组员写完后替换
*/

#include "util/date.h"

#include <cstddef>
#include <cstdio>
#include <string>
#include <ctime>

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

long long now_unix() { return static_cast<long long>(std::time(nullptr)); }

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

std::string now_string(bool time_fmt) {
    const std::time_t t = static_cast<time_t>(now_unix());
    std::tm tm{};

#ifdef _WIN32
    localtime_s(&tm, &t);
#else
    localtime_r(&t, &tm);
#endif

    char buf[32];
    if (time_fmt) {
        std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                      tm.tm_hour, tm.tm_min, tm.tm_sec);
    } else {
        std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
    }
    return buf;
}

std::string unix_to_ymd(long long t, bool time_fmt) {
    const std::time_t t_t = static_cast<time_t>(t);
    std::tm tm{};

#ifdef _WIN32
    localtime_s(&tm, &t_t);
#else
    localtime_r(&t_t, &tm);
#endif

    char buf[32];
    if (time_fmt) {
        std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                      tm.tm_hour, tm.tm_min, tm.tm_sec);
    } else {
        std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
    }
    return buf;
}

long long ymd_to_unix(const std::string& ymd, bool time_fmt) {
    int year = 0, mon = 0, day = 0, hour = 0, min = 0, sec = 0;
    int n = 0;

#ifdef _WIN32
    // 用 sscanf_s 避免 C4996 警告
    if (time_fmt) {
        n = sscanf_s(ymd.c_str(), "%d-%d-%d %d:%d:%d", &year, &mon, &day, &hour, &min, &sec);
        if (n != 6) return -1;
    } else {
        n = sscanf_s(ymd.c_str(), "%d-%d-%d", &year, &mon, &day);
        if (n != 3) return -1;
    }
#else
    if (time_fmt) {
        n = std::sscanf(ymd.c_str(), "%d-%d-%d %d:%d:%d", &year, &mon, &day, &hour, &min, &sec);
        if (n != 6) return -1;
    } else {
        n = std::sscanf(ymd.c_str(), "%d-%d-%d", &year, &mon, &day);
        if (n != 3) return -1;
    }
#endif

    std::tm tm{};
    tm.tm_year = year - 1900;  // tm_year 是距 1900 的年数
    tm.tm_mon = mon - 1;       // tm_mon 是 0..11
    tm.tm_mday = day;
    tm.tm_hour = hour;
    tm.tm_min = min;
    tm.tm_sec = sec;
    tm.tm_isdst = -1;  // 让系统根据日期自动判断夏令时

    std::time_t t = std::mktime(&tm);
    if (t == static_cast<std::time_t>(-1)) return -1;

    return static_cast<long long>(t);
}

}  // namespace date
}  // namespace nc
