/*
纯字符串处理
不是 HTML 结构处理
*/
#pragma once
#include <cstddef>
#include <string>

namespace nc {
namespace text {

std::string trim(const std::string& s);                               // 去掉首尾空白
std::string lower_ascii(const std::string& s);                        // 转为小写，非ASCII字符不变
std::string upper_ascii(const std::string& s);                        // 转为大写，非ASCII字符不变
std::string decode_entities(const std::string& s);                    // &nbsp; &amp; &#39; 等转换为字符
std::string strip_tags(const std::string& s);                         // 块级别标签转换为换行
std::string truncate_utf8(const std::string& s, std::size_t max_cp);  // 按码点截断UTF-8字符串
std::string json_escape(const std::string& s);                        // 转义为JSON字符串，给proto/json用

}  // namespace text
}  // namespace nc
/*
### strip_tags 语义
整段丢弃"<script>"和"<style>"内容，"<br>"、"<p>"、"</td>"、"</tr>"、"</div>"转换为换行，
其他标签直接丢弃，最后压缩空白（不解实体）
否则表格布局详情页会把“时间：xxx 地点：yyy”黏连成一行，正则提取失效

### truncate_utf8 语义
截断UTF-8字符串，保留指定数量的字符（非字节），防止把汉字劈开出现乱码
怀念Python...它的[:200]是按码点截断，可以直接解放大脑...
*/
