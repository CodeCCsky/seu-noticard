
#include "proto/json.h"

#include <cstddef>
#include <string>
#include <vector>
#include <map>
#include <utility>
#include <iomanip>
#include <locale>
#include <sstream>
#include <cerrno>
#include <cmath>
#include <cstdlib>

#include "util/text.h"

namespace nc {

namespace {

std::string number_to_text(double v) {
    std::ostringstream os;
    os.imbue(std::locale::classic());
    os << std::setprecision(17) << v;
    return os.str();
}

// 这里直接拿了 text.cpp 的
void append_utf8(std::string& out, unsigned int cp) {
    // 把 Unicode 码点转换到 UTF-8
    if (cp <= 0x7F) {  // 1 字节
        out.push_back(static_cast<char>(cp));
    } else if (cp <= 0x7FF) {  // 2 字节
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp <= 0xFFFF) {  // 3 字节
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {  // 4 字节
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

inline int hex_digit(char c) {
    if (c >= '0' && c <= '9') return static_cast<int>(c - '0');
    if (c >= 'a' && c <= 'f') return static_cast<int>(c - 'a' + 10);
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

inline int dec_digit(char c) {
    if (c >= '0' && c <= '9') return static_cast<int>(c - '0');
    return -1;
}

inline bool is_num_c(char c) { return c >= '0' && c <= '9'; }

struct Parser {
    const std::string& s;
    std::size_t pos;
    std::string* err;

    Parser(const std::string& text, std::size_t at, std::string* err) : s(text), pos(at), err(err) {}

    bool fail(const std::string& msg, std::size_t at = std::string::npos) {
        if (at == std::string::npos) at = pos;  // 一般出错都是在当前位置出错，干脆加个默认值
        if (at > s.size()) at = s.size();

        std::size_t line = 1, col = 1;
        for (std::size_t i = 0; i < at; i++) {
            unsigned char c = static_cast<unsigned char>(s[i]);
            if (c == '\n') {
                line++;
                col = 1;
            } else if ((c & 0xC0) != 0x80) {  // 不是续字节
                col++;
            }
        }

        if (err) {
            *err = "第 " + std::to_string(line) + " 行第 " + std::to_string(col) + "列：" + msg;
        }
        return false;
    }
    void skip_ws() {
        while (pos < s.size()) {
            char c = s[pos];
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
                pos++;
            } else {
                break;
            }
        }
    }
    bool read_hex4(unsigned int* out) {
        if (pos + 4 > s.size()) {
            return fail("\\u 转义需要 4 位十六进制");
        }

        unsigned int value = 0;
        for (int i = 0; i < 4; i++) {
            int d = hex_digit(s[pos + i]);
            if (d < 0) {
                return fail("\\u 后不是十六进制");
            }
            value = (value << 4) | static_cast<unsigned>(d);  // 左移四位相当于 x16
        }
        pos += 4;
        *out = value;
        return true;
    }
    bool parse_value(Json* out) {
        skip_ws();
        if (pos >= s.size()) {
            return fail("缺少 JSON 值");
        }
        char c = s[pos];
        switch (c) {
            case '{':
                return parse_object(out);
            case '[':
                return parse_array(out);
            case '"': {
                std::string str;
                if (!parse_string(&str)) {
                    return false;
                }
                *out = Json::str(str);
                return true;
            }
            case 't':
                if (s.compare(pos, 4, "true") == 0) {
                    pos += 4;
                    *out = Json::boolean(true);
                    return true;
                }
                return fail("非法字面量");
            case 'f':
                if (s.compare(pos, 5, "false") == 0) {
                    pos += 5;
                    *out = Json::boolean(false);
                    return true;
                }
                return fail("非法字面量");
            case 'n':
                if (s.compare(pos, 4, "null") == 0) {
                    pos += 4;
                    *out = Json();  // Null
                    return true;
                }
                return fail("非法字面量");
            default:
                if (c == '-' || is_num_c(c)) {
                    return parse_number(out);
                }
                return fail("非法字面量");
        }
    }

    bool parse_string(std::string* out) {
        out->clear();

        if (pos >= s.size() || s[pos] != '"') {
            return fail("字符串必须从双引号开始");
        }
        pos++;

        while (pos < s.size()) {
            unsigned char c = static_cast<unsigned char>(s[pos]);

            if (c == '"') {
                pos++;
                return true;
            }

            if (c == '\\') {
                pos++;
                if (pos >= s.size()) {
                    return fail("转义后面缺少字符");
                }

                char escape_c = s[pos++];
                switch (escape_c) {
                    case '"':
                        out->push_back('"');
                        break;
                    case '\\':
                        out->push_back('\\');
                        break;
                    case '/':
                        out->push_back('/');
                        break;
                    case 'b':
                        out->push_back('\b');
                        break;
                    case 'f':
                        out->push_back('\f');
                        break;
                    case 'n':
                        out->push_back('\n');
                        break;
                    case 'r':
                        out->push_back('\r');
                        break;
                    case 't':
                        out->push_back('\t');
                        break;
                    case 'u': {
                        unsigned int cp = 0;
                        if (!read_hex4(&cp)) {
                            return false;
                        }
                        if (cp >= 0xD800 && cp <= 0xDBFF) {
                            if (pos + 2 > s.size() || s[pos] != '\\' || s[pos + 1] != 'u') {
                                return fail("高代理后面缺少 \\u 低代理");
                            }
                            pos += 2;

                            unsigned low = 0;
                            if (!read_hex4(&low)) {
                                return false;
                            }
                            if (low < 0xDC00 || low > 0xDFFF) {
                                return fail("代理对不完整");
                            }
                            cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                        } else if (cp >= 0xDC00 && cp <= 0xDFFF) {
                            return fail("孤立的低代理");
                        }

                        append_utf8(*out, cp);
                        break;
                    }
                    default:
                        return fail("不支持的转义字符");
                }
            } else if (c < 0x20) {
                return fail("字符串里存在未转义的控制字符");
            } else {
                out->push_back(static_cast<char>(c));
                pos++;
            }
        }
        return fail("字符串未结束");
    }

    bool parse_number(Json* out) {
        const std::size_t start = pos;

        if (pos < s.size() && s[pos] == '-') {
            pos++;
        }
        if (pos >= s.size()) {
            return fail("数字不完整");
        }

        if (s[pos] == '0') {
            pos++;
            if (pos < s.size() && is_num_c(s[pos])) {
                return fail("数字不能有前导 0");
            }
        } else if (s[pos] >= '1' && s[pos] <= '9') {
            pos++;
            while (pos < s.size() && is_num_c(s[pos])) {
                pos++;
            }
        } else {
            return fail("数字不完整");
        }

        if (pos < s.size() && s[pos] == '.') {
            pos++;
            if (pos >= s.size() || !is_num_c(s[pos])) {
                return fail("小数点后缺少数字");
            }
            while (pos < s.size() && is_num_c(s[pos])) {
                pos++;
            }
        }

        if (pos < s.size() && (s[pos] == 'e' || s[pos] == 'E')) {
            pos++;
            if (pos < s.size() && (s[pos] == '+' || s[pos] == '-')) {
                pos++;
            }
            if (pos >= s.size() || !is_num_c(s[pos])) {
                return fail("指数部分缺少数字");
            }
            while (pos < s.size() && is_num_c(s[pos])) {
                pos++;
            }
        }

        const std::string token = s.substr(start, pos - start);

        errno = 0;
        char* end = nullptr;
        const double value = std::strtod(token.c_str(), &end);
        if (end != token.c_str() + token.size() || errno == ERANGE || !std::isfinite(value)) {
            return fail("数字超出可表示范围", start);
        }

        *out = Json::num(value);
        return true;
    }

    bool parse_array(Json* out) {
        pos++;  // 跳过 '['
        Json arr = Json::array();

        skip_ws();
        if (pos < s.size() && s[pos] == ']') {
            pos++;
            *out = arr;
            return true;
        }

        while (true) {
            Json value;
            if (!parse_value(&value)) {
                return false;
            }
            arr.push(value);

            skip_ws();
            if (pos >= s.size()) {
                return fail("数组没有结束");
            }
            if (s[pos] == ']') {
                pos++;
                *out = arr;
                return true;
            }
            if (s[pos] != ',') {
                return fail("数组元素之间必须为逗号");
            }
            pos++;
            skip_ws();
        }
    }

    bool parse_object(Json* out) {
        pos++;  // 跳过 {
        Json obj = Json::object();

        skip_ws();
        if (pos < s.size() && s[pos] == '}') {
            pos++;
            *out = obj;
            return true;
        }
        while (true) {
            skip_ws();
            if (pos >= s.size()) {
                return fail("对象没有结束");
            }
            if (s[pos] != '"') {
                return fail("对象的键必须是字符串");
            }

            std::string key;
            if (!parse_string(&key)) {
                return false;
            }

            skip_ws();
            if (pos >= s.size() || s[pos] != ':') {
                return fail("键后面需要有冒号");
            }
            pos++;

            Json value;
            if (!parse_value(&value)) {
                return false;
            }
            obj.set(key, value);

            skip_ws();
            if (pos >= s.size()) {
                return fail("对象没有结束");
            }
            if (s[pos] == '}') {
                pos++;
                *out = obj;
                return true;
            }

            if (s[pos] != ',') {
                return fail("对象成员之间需要逗号");
            }
            pos++;
        }
    }
};

}  // namespace

Json::Json(Json&& other) noexcept
    : t_(other.t_),
      b_(other.b_),
      num_(other.num_),
      str_(std::move(other.str_)),
      arr_(std::move(other.arr_)),
      obj_(std::move(other.obj_)) {
    other.t_ = Null;
    other.b_ = false;
    other.num_ = 0.0;
    other.str_.clear();
    other.arr_.clear();
    other.obj_.clear();
}

Json& Json::operator=(Json&& other) noexcept {
    if (this == &other) {
        return *this;
    }
    t_ = other.t_;
    b_ = other.b_;
    num_ = other.num_;
    str_ = std::move(other.str_);
    arr_ = std::move(other.arr_);
    obj_ = std::move(other.obj_);
    other.t_ = Null;
    other.b_ = false;
    other.num_ = 0.0;
    other.str_.clear();
    other.arr_.clear();
    other.obj_.clear();
    return *this;
}

// 工厂函数
Json Json::object() {
    Json j;
    j.t_ = Obj;
    return j;
}
Json Json::array() {
    Json j;
    j.t_ = Arr;
    return j;
}
Json Json::str(const std::string& v) {
    Json j;
    j.t_ = Str;
    j.str_ = v;
    return j;
}
Json Json::num(double v) {
    Json j;
    j.t_ = Num;
    j.num_ = v;
    return j;
}
Json Json::boolean(bool v) {
    Json j;
    j.t_ = Bool;
    j.b_ = v;
    return j;
}

// 只读方法
Json::Type Json::type() const { return t_; }
bool Json::is_null() const { return t_ == Null; }

const std::string& Json::as_str() const {
    // 调用方错误调用时返回空值（毕竟我们不用错误，只能这么做了 =/）
    static const std::string empty;
    if (t_ != Str) {
        return empty;
    }
    return str_;
}
double Json::as_num() const {
    if (t_ != Num) return 0;
    return num_;
}
bool Json::as_bool() const {
    if (t_ != Bool) return false;
    return b_;
}

const Json* Json::get(const std::string& key) const {
    if (t_ != Obj) return nullptr;  // 不是 object，视作"没有该 key"
    auto it = obj_.find(key);
    return it == obj_.end() ? nullptr : &it->second;
}

const Json* Json::at(std::size_t i) const {
    if (t_ != Arr || i >= arr_.size()) return nullptr;
    return &arr_[i];
}

std::size_t Json::size() const {
    if (t_ == Arr) return arr_.size();
    if (t_ == Obj) return obj_.size();
    return 0;
}

// 修改方法

void Json::set(const std::string& k, const Json& v) {
    if (t_ == Null) {
        t_ = Obj;
    }
    if (t_ != Obj) {
        return;
    }
    obj_[k] = v;
}
void Json::push(const Json& v) {
    if (t_ == Null) {
        t_ = Arr;
    }
    if (t_ != Arr) {
        return;
    }
    arr_.push_back(v);
}

std::string Json::dump() const {
    switch (t_) {
        case Null:
            return "null";
        case Bool:
            return b_ ? "true" : "false";
        case Num:
            return number_to_text(num_);
        case Str:
            return "\"" + text::json_escape(str_) + "\"";
        case Arr: {
            std::string out = "[";
            for (std::size_t i = 0; i < arr_.size(); ++i) {
                if (i != 0) {
                    out += ",";
                }
                out += arr_[i].dump();
            }
            out += "]";
            return out;
        }
        case Obj: {
            std::string out = "{";
            bool first = true;
            for (auto it = obj_.begin(); it != obj_.end(); ++it) {
                if (!first) {
                    out += ",";
                }
                first = false;
                out += "\"";
                out += text::json_escape(it->first);
                out += "\":";
                out += it->second.dump();
            }
            out += "}";
            return out;
        }
    }
    return "null";
}

bool Json::parse(const std::string& s, Json* out, std::string* err) {
    if (out != nullptr) {
        *out = Json();  // 失败时保持 Null
    }
    if (err != nullptr) {
        err->clear();
    }
    if (out == nullptr) {
        if (err != nullptr) {
            *err = "第 1 行第 1 列：输出指针为空";
        }
        return false;
    }

    std::size_t start = 0;
    if (s.size() >= 3 && static_cast<unsigned char>(s[0]) == 0xEF && static_cast<unsigned char>(s[1]) == 0xBB &&
        static_cast<unsigned char>(s[2]) == 0xBF) {
        start = 3;
    }

    Parser p(s, start, err);
    Json value;

    p.skip_ws();
    if (!p.parse_value(&value)) {
        return false;
    }
    p.skip_ws();
    if (p.pos != s.size()) {
        return p.fail("json 值后还有多余内容", p.pos);
    }

    *out = value;
    return true;
}

}  // namespace nc
