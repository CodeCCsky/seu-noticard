/*
统一的成功/失败+消息返回类型，只给需要错误消息的地方用
*/

/*
在写 db 模块的 .h 时发现如果全用 bool 和 string* err 回传状态信息过于丑陋，遂拷打 AI，有了这么个解决方案
不想用 C++ 异常处理机制，因为太麻烦了，我不会用（）
已经被Python的异常处理机制腐蚀大脑了 =(
*/

#pragma once
#include <string>
#include <utility>

namespace nc {

struct Status {
    bool ok = false;  // 默认失败
    std::string msg;  // 错误信息
    static Status Ok() { return {true, {}}; }
    static Status Error(std::string m) { return {false, std::move(m)}; }
    // 移到右值可以直接转移，提升性能
    explicit operator bool() const { return ok; }  // 禁止隐式转换，防止一些神秘情况出现
};

}  // namespace nc
