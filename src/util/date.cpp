/*
非正式日期解析与格式化
默认本地时区
*/

#include "util/date.h"

#include <cstddef>
#include <cstdio>
#include <ctime>
#include <string>

namespace nc {
namespace date {

namespace {

bool is_digit(char c) {
    const unsigned char u = static_cast<unsigned char>(c);
    return u >= static_cast<unsigned char>('0') && u <= static_cast<unsigned char>('9');
}

int digit_value(char c) {
    return static_cast<int>(static_cast<unsigned char>(c) - static_cast<unsigned char>('0'));
}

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

bool valid_date(int year, int month, int day) {
    return month >= 1 && month <= 12 && day >= 1 && day <= days_in_month(year, month);
}

bool match_bytes(const std::string& s, std::size_t pos, const char* text) {
    std::size_t len = 0;
    while (text[len] != '\0') {
        ++len;
    }
    if (pos > s.size() || s.size() - pos < len) {
        return false;
    }
    for (std::size_t i = 0; i < len; ++i) {
        if (static_cast<unsigned char>(s[pos + i]) != static_cast<unsigned char>(text[i])) {
            return false;
        }
    }
    return true;
}

bool preceded_by_chinese_year(const std::string& s, std::size_t pos) {
    return pos >= 3 && match_bytes(s, pos - 3, "\xE5\xB9\xB4");
}

bool parse_digits(const std::string& s, std::size_t pos, std::size_t count, int& value) {
    if (pos > s.size() || s.size() - pos < count) {
        return false;
    }
    int v = 0;
    for (std::size_t i = 0; i < count; ++i) {
        if (!is_digit(s[pos + i])) {
            return false;
        }
        v = v * 10 + digit_value(s[pos + i]);
    }
    value = v;
    return true;
}

// 读取 1 到 2 位数字；超过 2 位视为非法，避免把长数字串当成日期的一部分。
bool parse_loose_number(const std::string& s, std::size_t& pos, int& value) {
    const std::size_t begin = pos;
    int v = 0;
    while (pos < s.size() && is_digit(s[pos]) && pos - begin < 2) {
        v = v * 10 + digit_value(s[pos]);
        ++pos;
    }
    if (pos == begin) {
        return false;
    }
    if (pos < s.size() && is_digit(s[pos])) {
        return false;
    }
    value = v;
    return true;
}

bool parse_full_date_at(const std::string& s, std::size_t start, int& year, int& month, int& day,
                        std::size_t& end) {
    int y = 0;
    if (!parse_digits(s, start, 4, y)) {
        return false;
    }
    std::size_t p = start + 4;
    if (p >= s.size()) {
        return false;
    }

    const bool chinese = match_bytes(s, p, "\xE5\xB9\xB4");
    char sep1 = 0;
    if (chinese) {
        p += 3;
    } else {
        sep1 = s[p];
        if (sep1 != '-' && sep1 != '/' && sep1 != '.') {
            return false;
        }
        ++p;
    }

    int m = 0;
    if (!parse_loose_number(s, p, m)) {
        return false;
    }
    if (chinese) {
        if (!match_bytes(s, p, "\xE6\x9C\x88")) {
            return false;
        }
        p += 3;
    } else {
        if (p >= s.size() || s[p] != sep1) {
            return false;
        }
        ++p;
    }

    int d = 0;
    if (!parse_loose_number(s, p, d)) {
        return false;
    }
    if (chinese && match_bytes(s, p, "\xE6\x97\xA5")) {
        p += 3;
    }

    if (!valid_date(y, m, d)) {
        return false;
    }
    year = y;
    month = m;
    day = d;
    end = p;
    return true;
}

bool find_date(const std::string& s, int year_hint, int& year, int& month, int& day, std::size_t& end) {
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (!is_digit(s[i])) {
            continue;
        }
        if (i > 0 && is_digit(s[i - 1])) {
            continue;
        }

        int full_year = 0;
        int full_month = 0;
        int full_day = 0;
        std::size_t full_end = 0;
        if (parse_full_date_at(s, i, full_year, full_month, full_day, full_end)) {
            year = full_year;
            month = full_month;
            day = full_day;
            end = full_end;
            return true;
        }

        if (preceded_by_chinese_year(s, i)) {
            continue;
        }

        // 只有月日的“9月3日”形式，年份由 year_hint 补。
        {
            std::size_t p = i;
            int m = 0;
            if (parse_loose_number(s, p, m) && match_bytes(s, p, "\xE6\x9C\x88")) {
                p += 3;
                int d = 0;
                if (parse_loose_number(s, p, d)) {
                    if (match_bytes(s, p, "\xE6\x97\xA5")) {
                        p += 3;
                    }
                    if (year_hint != 0 && valid_date(year_hint, m, d)) {
                        year = year_hint;
                        month = m;
                        day = d;
                        end = p;
                        return true;
                    }
                }
            }
        }

        // 只有月日的“09-03”形式；前面紧跟数字或分隔符时说明它是更大日期的一部分。
        bool numeric_start = true;
        if (i > 0) {
            const char prev = s[i - 1];
            if (is_digit(prev) || prev == '-' || prev == '/' || prev == '.') {
                numeric_start = false;
            }
        }
        if (numeric_start) {
            std::size_t p = i;
            int m = 0;
            if (parse_loose_number(s, p, m) && p < s.size() &&
                (s[p] == '-' || s[p] == '/' || s[p] == '.')) {
                ++p;
                int d = 0;
                if (parse_loose_number(s, p, d) && year_hint != 0 && valid_date(year_hint, m, d)) {
                    year = year_hint;
                    month = m;
                    day = d;
                    end = p;
                    return true;
                }
            }
        }
    }
    return false;
}

bool parse_time_at(const std::string& s, std::size_t start, std::size_t& end, int& hour, int& minute,
                   int& second) {
    std::size_t p = start;
    int h = 0;
    if (!parse_loose_number(s, p, h) || h > 23) {
        return false;
    }
    int m = 0;
    int sec = 0;
    if (p < s.size() && s[p] == ':') {
        ++p;
        if (!parse_loose_number(s, p, m) || m > 59) {
            return false;
        }
        if (p < s.size() && s[p] == ':') {
            ++p;
            if (!parse_loose_number(s, p, sec) || sec > 59) {
                return false;
            }
        }
    }
    if (p < s.size() && s[p] == ':') {
        return false;
    }
    hour = h;
    minute = m;
    second = sec;
    end = p;
    return true;
}

bool parse_exact_ymd(const std::string& s, bool time_fmt, int& year, int& month, int& day, int& hour,
                     int& minute, int& second) {
    if (time_fmt) {
        if (s.size() != 19 || s[4] != '-' || s[7] != '-' || s[10] != ' ' || s[13] != ':' ||
            s[16] != ':') {
            return false;
        }
    } else {
        if (s.size() != 10 || s[4] != '-' || s[7] != '-') {
            return false;
        }
    }

    int y = 0;
    int mo = 0;
    int d = 0;
    if (!parse_digits(s, 0, 4, y) || !parse_digits(s, 5, 2, mo) || !parse_digits(s, 8, 2, d)) {
        return false;
    }
    if (!valid_date(y, mo, d)) {
        return false;
    }

    int h = 0;
    int mi = 0;
    int sec = 0;
    if (time_fmt) {
        if (!parse_digits(s, 11, 2, h) || !parse_digits(s, 14, 2, mi) || !parse_digits(s, 17, 2, sec)) {
            return false;
        }
        if (h > 23 || mi > 59 || sec > 59) {
            return false;
        }
    }

    year = y;
    month = mo;
    day = d;
    hour = h;
    minute = mi;
    second = sec;
    return true;
}

std::string format_tm(const std::tm& tm, bool time_fmt) {
    char buf[32];
    int written = 0;
    if (time_fmt) {
        written = std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d", tm.tm_year + 1900,
                                tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
    } else {
        written = std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", tm.tm_year + 1900, tm.tm_mon + 1,
                                tm.tm_mday);
    }
    if (written <= 0 || written >= static_cast<int>(sizeof(buf))) {
        return std::string();
    }
    return std::string(buf, static_cast<std::size_t>(written));
}

}  // namespace

bool parse_loose_ymd(const std::string& s, int year_hint, std::string& out_ymd, bool time_fmt) {
    out_ymd.clear();

    int year = 0;
    int month = 0;
    int day = 0;
    std::size_t end = 0;
    if (!find_date(s, year_hint, year, month, day, end)) {
        return false;
    }

    int hour = 0;
    int minute = 0;
    int second = 0;
    if (time_fmt) {
        std::size_t p = end;
        while (p < s.size() && (s[p] == ' ' || s[p] == '\t' || s[p] == '\r' || s[p] == '\n')) {
            ++p;
        }
        if (p + 1 < s.size() && (s[p] == 'T' || s[p] == 't') && is_digit(s[p + 1])) {
            ++p;
        }
        if (p < s.size() && is_digit(s[p])) {
            std::size_t time_end = 0;
            if (!parse_time_at(s, p, time_end, hour, minute, second)) {
                return false;
            }
        }
    }

    char buf[32];
    int written = 0;
    if (time_fmt) {
        written = std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d", year, month, day,
                                hour, minute, second);
    } else {
        written = std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", year, month, day);
    }
    if (written <= 0 || written >= static_cast<int>(sizeof(buf))) {
        return false;
    }
    out_ymd.assign(buf, static_cast<std::size_t>(written));
    return true;
}

long long ymd_to_unix(const std::string& ymd, bool time_fmt) {
    int year = 0;
    int month = 0;
    int day = 0;
    int hour = 0;
    int minute = 0;
    int second = 0;
    if (!parse_exact_ymd(ymd, time_fmt, year, month, day, hour, minute, second)) {
        return 0;
    }

    std::tm tm = {};
    tm.tm_year = year - 1900;
    tm.tm_mon = month - 1;
    tm.tm_mday = day;
    tm.tm_hour = hour;
    tm.tm_min = minute;
    tm.tm_sec = second;
    tm.tm_isdst = -1;
    const std::time_t t = std::mktime(&tm);
    if (t == static_cast<std::time_t>(-1)) {
        return 0;
    }
    return static_cast<long long>(t);
}

std::string unix_to_ymd(long long t, bool time_fmt) {
    if (t <= 0) {
        return std::string();
    }
    const std::time_t tt = static_cast<std::time_t>(t);
    std::tm tm = {};
    if (localtime_s(&tm, &tt) != 0) {
        return std::string();
    }
    return format_tm(tm, time_fmt);
}

std::string now_string(bool time_fmt) {
    const std::time_t now = std::time(nullptr);
    if (now <= 0) {
        return std::string();
    }
    std::tm tm = {};
    if (localtime_s(&tm, &now) != 0) {
        return std::string();
    }
    return format_tm(tm, time_fmt);
}

}  // namespace date
}  // namespace nc
