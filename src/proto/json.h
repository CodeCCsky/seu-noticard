/*
最小 JSON 解析与序列化
只支持标准 JSON
*/
#pragma once
#include <cstddef>
#include <string>
#include <vector>
#include <map>

namespace nc {

class Json {  // 值类型
public:
    enum Type { Null, Bool, Num, Str, Arr, Obj };

    // rule of 5
    Json() = default;                        // 默认 null
    Json(const Json&) = default;             // 拷贝构造
    Json& operator=(const Json&) = default;  // 拷贝复制运算
    Json(Json&& o) noexcept;                 // 移动构造
    Json& operator=(Json&& o) noexcept;      // 移动赋值运算，深拷贝
    ~Json() = default;                       // 析构

    // 静态成员函数
    static bool parse(const std::string& s, Json* out, std::string* err);
    static Json object();
    static Json array();
    static Json str(const std::string& v);
    static Json num(double v);
    static Json boolean(bool v);

    std::string dump() const;
    Type type() const;
    bool is_null() const;
    const std::string& as_str() const;
    double as_num() const;
    bool as_bool() const;
    const Json* get(const std::string& key) const;
    const Json* at(std::size_t i) const;
    std::size_t size() const;

    void set(const std::string& k, const Json& v);
    void push(const Json& v);

private:
    Type t_ = Null;
    bool b_ = false;
    double num_ = 0.0;
    std::string str_;
    std::vector<Json> arr_;
    std::map<std::string, Json> obj_;
};

}  // namespace nc
