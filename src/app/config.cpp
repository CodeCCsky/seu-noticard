
#include "app/config.h"

#include <cstddef>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <cmath>
#include <limits>
#include <utility>
#include <windows.h>

#include "util/status.h"
#include "proto/json.h"

namespace nc {
namespace config {

namespace {

const char* const kDefaultConfigDir = "./config";

const char* const kDefaultSitesJsonFileName = "sites.json";
const char* const kDefaultSitesJson = R"JSON(
{
  "defaults": {
    "rateLimitMs": 3000,
    "timeoutMs": 20000,
    "detailLimit": 60
  },
  "sites": [
    { "key": "jwc", "name": "教务处", "host": "https://jwc.seu.edu.cn",
      "channels": [
        { "key": "jwxx", "name": "教务信息", "url": "/jwxx/list.htm", "enabled": true,
          "itemClass": ["news-list-item"], "dateClass": ["news-item-date-ym"],
          "contentClass": ["wp_articlecontent"], "allowExternal": false },
        { "key": "xjgl", "name": "学籍管理", "url": "/xjgl/list.htm", "enabled": true,
          "itemClass": ["news-list-item"], "dateClass": ["news-item-date-ym"],
          "contentClass": ["wp_articlecontent"], "allowExternal": false }
      ] },
    { "key": "xsc", "name": "学生处", "host": "https://xsc.seu.edu.cn",
      "channels": [
        { "key": "tzgg", "name": "通知公告", "url": "/64952/list.htm", "enabled": true,
          "itemClass": ["news"], "dateClass": ["news_meta"],
          "contentClass": ["wp_articlecontent"], "allowExternal": false }
      ] }
  ]
}
)JSON";

const char* const kDefaultTagsJsonFileName = "tags.json";
const char* const kDefaultTagsJson = R"JSON(
{
  "threshold": 2,
  "tags": [
    { "key": "course",    "name": "选课", "kw": ["选课", "退课", "补选", "课程", "学分", "上课"] },
    { "key": "exam",      "name": "考试", "kw": ["考试", "考场", "补考", "四六级", "期末考试"] },
    { "key": "lecture",   "name": "讲座", "kw": ["讲座", "学术报告", "报告会", "论坛"] },
    { "key": "contest",   "name": "竞赛", "kw": ["竞赛", "大赛", "挑战杯", "数学建模"] },
    { "key": "recommend", "name": "推免", "kw": ["推免", "保研", "免试", "直博"] },
    { "key": "award",     "name": "奖助", "kw": ["奖学金", "助学金", "评优", "助学"] },
    { "key": "training",  "name": "培养", "kw": ["转专业", "分流", "培养方案", "实习"] },
    { "key": "other",     "name": "其他", "kw": [] }
  ]
}
)JSON";

const char* const kDefaultFieldsJsonFileName = "fields.json";
const char* const kDefaultFieldsJson = R"JSON(
{
  "time":     ["时间", "活动时间", "举办时间", "讲座时间", "考试时间"],
  "place":    ["地点", "地址", "举办地", "活动地点", "考试地点"],
  "host":     ["主办", "承办", "主办单位", "主讲人", "报告人"],
  "deadline": ["截止", "截止时间", "报名截止", "申请截止", "截止日期"]
}
)JSON";

const char* const kTagsType[] = {"course", "exam", "lecture", "contest", "recommend", "award", "training", "other"};

// 这里直接拿了 db 的代码过来用了，反正要干的事情差不多
std::wstring widen_utf8(const std::string& s) {
    if (s.empty()) {
        return std::wstring();
    }
    const int n = ::MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) {
        return std::wstring();
    }
    std::wstring w(static_cast<std::size_t>(n), L'\0');
    if (::MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), &w[0], n) <= 0) {
        return std::wstring();
    }
    return w;
}

Status ensure_dir(const std::string& path) {
    const std::size_t slash_pos = path.find_last_of("/\\");
    if (slash_pos == std::string::npos) {
        return Status::Ok();
    }
    const std::string parent = path.substr(0, slash_pos);
    if (parent.empty() || (parent.size() == 2 && parent[1] == ':')) {
        return Status::Ok();  // 没有父目录或是已经是盘符根目录
    }

    const std::wstring w = widen_utf8(parent);
    if (w.empty()) {
        return Status::Error("数据目录不是合法 UTF-8");
    }

    for (std::size_t i = 0; i < w.size(); i++) {
        if (w[i] != L'/' && w[i] != L'\\') {
            continue;
        }
        if (i == 0 || w[i - 1] == L'/' || w[i - 1] == L'\\') {
            continue;
        }
        const std::wstring part = w.substr(0, i);
        if (part.size() == 2 && part[1] == L':') {
            continue;
        }
        if (!::CreateDirectoryW(part.c_str(), nullptr)) {
            const DWORD code = ::GetLastError();
            if (code != ERROR_ALREADY_EXISTS) {
                return Status::Error("无法创建数据目录（Win32 错误 " + std::to_string(code) + "）");
            }
        }
    }
    if (!::CreateDirectoryW(w.c_str(), nullptr)) {
        const DWORD code = ::GetLastError();
        if (code != ERROR_ALREADY_EXISTS) {
            return Status::Error("无法创建数据目录（Win32 错误 " + std::to_string(code) + "）");
        }
    }
    return Status::Ok();
}

std::string join_path(const std::string& dir, const std::string& name) {
    if (dir.empty()) {
        return name;
    }
    char last = dir[dir.size() - 1];
    if (last == '/' || last == '\\') {
        return dir + name;
    }
    return dir + '/' + name;
}

Status read_file(const std::string& path, std::string* out, bool* exists) {
    out->clear();
    *exists = false;

    std::ifstream in(path.c_str(), std::ios::binary);
    if (!in) {
        return Status::Ok();  // 缺少文件
    }

    *exists = true;
    std::ostringstream oss;
    oss << in.rdbuf();
    if (oss.bad()) {
        return Status::Error("读取文件失败：" + path);
    }

    *out = oss.str();
    return Status::Ok();
}

Status write_file(const std::string& path, const std::string& content) {
    // 不会创建目录

    std::ofstream out(path.c_str(), std::ios::binary | std::ios::trunc);
    if (!out) {
        return Status::Error("写入文件失败：" + path);
    }

    out.write(content.data(), static_cast<std::streamsize>(content.size()));
    if (out.bad()) {
        return Status::Error("写入文件失败：" + path);
    }

    out.close();
    return Status::Ok();
}

Status load_json_file(const std::string& path, const char* fallback, const char* display_name, Json* out) {
    std::string text;
    bool exists = false;

    Status st = read_file(path, &text, &exists);
    if (!st) return st;

    if (!exists) {
        text = fallback;
    }

    std::string err;
    if (!Json::parse(text, out, &err)) {
        return Status::Error(std::string(display_name) + ":" + err);
    }
    return Status::Ok();
}

Status get_string(const Json& obj, const char* key, std::string* out, bool required = true,
                  const std::string fallback = "") {
    const Json* v = obj.get(key);
    if (v == nullptr) {
        if (required) {
            return Status::Error("字段 " + std::string(key) + " 不存在");
        }
        *out = fallback;
        return Status::Ok();
    }

    if (v->type() != Json::Str) {
        return Status::Error("类型不匹配：字段 " + std::string(key) + " 不是 Str");
    }
    *out = v->as_str();
    return Status::Ok();
}

Status get_int(const Json& obj, const char* key, int* out, bool required = true, int fallback = 0) {
    const Json* v = obj.get(key);
    if (v == nullptr) {
        if (required) {
            return Status::Error("字段 " + std::string(key) + " 不存在");
        }
        *out = fallback;
        return Status::Ok();
    }

    if (v->type() != Json::Num) {
        return Status::Error("类型不匹配：字段 " + std::string(key) + " 不是 Num");
    }

    const double d = v->as_num();
    if (!std::isfinite(d) || d < static_cast<double>(std::numeric_limits<int>::min()) ||
        d > static_cast<double>(std::numeric_limits<int>::max()) || d != static_cast<double>(static_cast<int>(d))) {
        return Status::Error("key " + std::string(key) + " 必须是整数");
    }

    *out = static_cast<int>(d);
    return Status::Ok();
}

Status get_bool(const Json& obj, const char* key, bool* out, bool required = true, bool fallback = false) {
    const Json* v = obj.get(key);
    if (v == nullptr) {
        if (required) {
            return Status::Error("字段 " + std::string(key) + " 不存在");
        }
        *out = fallback;
        return Status::Ok();
    }

    if (v->type() != Json::Bool) {
        return Status::Error("类型不匹配：字段 " + std::string(key) + " 不是 Bool");
    }

    *out = v->as_bool();
    return Status::Ok();
}

Status get_string_array(const Json& obj, const char* key, std::vector<std::string>* out, bool required = true,
                        std::vector<std::string> fallback = {}) {
    const Json* v = obj.get(key);
    if (v == nullptr) {
        if (required) {
            return Status::Error("字段 " + std::string(key) + "不存在");
        }
        *out = fallback;
        return Status::Ok();
    }

    if (v->type() != Json::Arr) {
        return Status::Error("类型不匹配：字段 " + std::string(key) + " 不是 Arr");
    }

    std::vector<std::string> values;
    values.reserve(v->size());
    for (std::size_t i = 0; i < v->size(); i++) {
        const Json* item = v->at(i);
        if (item == nullptr || item->type() != Json::Str) {
            return Status::Error("字段 " + std::string(key) + " 的第 " + std::to_string(i) + " 项不是字符串");
        }
        values.push_back(item->as_str());
    }
    *out = values;
    return Status::Ok();
}

Status check_field(const Json& obj, const char* key, Json::Type expected, const Json** value, bool required = true,
                   bool check_arr_size = true, int min_arr_size = 1) {
    // 检查字段是否正确，不是只检查 field！
    const Json* v = obj.get(key);

    if (v == nullptr) {
        if (required) {
            return Status::Error(std::string("缺少字段：") + key);
        }
        *value = nullptr;
        return Status::Ok();
    }

    if (v->type() != expected) {
        return Status::Error(std::string("字段类型错误：") + key);
    }

    if (check_arr_size && v->type() == Json::Arr && v->size() < min_arr_size) {
        return Status::Error(std::string(key) + " 字段至少要有 " + std::to_string(min_arr_size) + " 个元素");
    }

    *value = v;
    return Status::Ok();
}

// 这三个 load 写得我有些死了，怎么会这么复杂，我怀念 Python 基本上什么都不用考虑就可以直接用的 json... =(

Status load_sites(const std::string& path, Config* config) {
    if (config == nullptr) return Status::Error("Config 输出指针为空");

    std::string text;
    bool exists = false;
    Status st = read_file(path, &text, &exists);
    if (!st) return st;
    if (!exists) {
        text = kDefaultSitesJson;
    }

    Json root;
    std::string json_err;
    if (!Json::parse(text, &root, &json_err)) {
        return Status::Error("sites.json:" + json_err);
    }

    // defaults

    const Json* defaults = nullptr;
    st = check_field(root, "defaults", Json::Obj, &defaults, false);
    if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);
    if (defaults != nullptr) {
        int rate_limit_ms, timeout_ms, detail_limit;

        st = get_int(*defaults, "rateLimitMs", &rate_limit_ms, false, 3000);
        if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);

        st = get_int(*defaults, "timeoutMs", &timeout_ms, false, 20000);
        if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);

        st = get_int(*defaults, "detailLimit", &detail_limit, false, 60);
        if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);

        config->rate_limit_ms = rate_limit_ms;
        config->timeout_ms = timeout_ms;
        config->detail_limit = detail_limit;
    }

    // sites
    const Json* sites = nullptr;
    st = check_field(root, "sites", Json::Arr, &sites);
    if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);

    std::vector<SiteConfig> site_configs;

    for (std::size_t i = 0; i < sites->size(); i++) {
        const auto site = sites->at(i);
        if (site == nullptr || site->type() != Json::Obj) { // 要记得先判断这个项本身合不合法，要不然读坏的 json 时出来的错误会误导人
            return Status::Error("解析 " + path + " 时出错：sites 的元素必须是对象");
        }

        std::string key;
        st = get_string(*site, "key", &key);
        if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);
        for (const auto& si : site_configs)
            if (si.key == key) return Status::Error("解析 " + path + " 时出错：站点 key " + key + "重复");

        std::string name;
        st = get_string(*site, "name", &name);
        if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);

        std::string host;
        st = get_string(*site, "host", &host);
        if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);
        if (!(host.substr(0, 7) == "http://" || host.substr(0, 8) == "https://"))
            return Status::Error("解析 " + path + " 时出错：host 必须以 \"https://\" 或 \"http://\" 开头");
        if (host[host.size() - 1] == '/') return Status::Error("解析 " + path + " 时出错：host 不能以 \"/\" 结尾");

        std::vector<ChannelConfig> channel_configs;
        const Json* channels_p = nullptr;
        st = check_field(*site, "channels", Json::Arr, &channels_p);
        if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);
        for (std::size_t j = 0; j < channels_p->size(); j++) {
            const auto channel_p = channels_p->at(j);
            if (channel_p == nullptr || channel_p->type() != Json::Obj) {
                return Status::Error("解析 " + path + " 时出错：channel_p 的元素必须是对象");
            }

            std::string channel_key;
            st = get_string(*channel_p, "key", &channel_key);
            if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);
            for (const auto& ch : channel_configs)
                if (ch.key == channel_key)
                    return Status::Error("解析 " + path + " 时出错：栏目 key " + channel_key + " 重复");

            std::string channel_name;
            st = get_string(*channel_p, "name", &channel_name, false, "");
            if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);

            std::string url;
            st = get_string(*channel_p, "url", &url);
            if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);
            if (url.empty()) return Status::Error("解析 " + path + " 时出错：url 不能为空");

            std::vector<std::string> item_class;
            st = get_string_array(*channel_p, "itemClass", &item_class);
            if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);
            if (item_class.size() == 0) return Status::Error("解析 " + path + " 时出错：itemClass 不能为空数组");

            std::vector<std::string> date_class;
            st = get_string_array(*channel_p, "dateClass", &date_class, false, {});
            if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);

            std::vector<std::string> content_class;
            st = get_string_array(*channel_p, "contentClass", &content_class);
            if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);
            if (content_class.size() == 0) return Status::Error("解析 " + path + " 时出错：contentClass 不能为空数组");

            bool enabled;
            st = get_bool(*channel_p, "enabled", &enabled, false, true);
            if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);

            bool allow_external;
            st = get_bool(*channel_p, "allowExternal", &allow_external, false, false);
            if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);

            ChannelConfig channel_config;
            channel_config.key = channel_key;
            channel_config.name = channel_name;
            channel_config.url = url;
            channel_config.item_class = item_class;
            channel_config.date_class = date_class;
            channel_config.content_class = content_class;
            channel_config.enabled = enabled;
            channel_config.allow_external = allow_external;

            channel_configs.push_back(std::move(channel_config));  // 因为数据量确实可能较大，遂用 move
        }

        SiteConfig site_config;
        site_config.key = key;
        site_config.name = name;
        site_config.host = host;
        site_config.channels = std::move(channel_configs);

        site_configs.push_back(std::move(site_config));
    }

    config->sites = std::move(site_configs);
    return Status::Ok();
}

Status load_tags(const std::string& path, Config* config) {
    if (config == nullptr) return Status::Error("Config 输出指针为空");

    std::string text;
    bool exists = false;
    Status st = read_file(path, &text, &exists);
    if (!st) return st;
    if (!exists) {
        text = kDefaultTagsJson;
    }

    Json root;
    std::string json_err;
    if (!Json::parse(text, &root, &json_err)) {
        return Status::Error("tags.json:" + json_err);
    }

    int threshold;
    st = get_int(root, "threshold", &threshold, false, 2);
    if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);

    const Json* tags_p;
    st = check_field(root, "tags", Json::Arr, &tags_p);
    if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);

    std::vector<TagRule> tag_rules;

    for (std::size_t i = 0; i < tags_p->size(); i++) {
        const auto tag = tags_p->at(i);
        if (tag == nullptr || tag->type() != Json::Obj) {
            return Status::Error("解析 " + path + " 时出错：tags 的元素必须是对象");
        }

        std::string key;
        st = get_string(*tag, "key", &key);
        if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);
        bool in_tag_types = false;
        for (const auto& tag_type : kTagsType) {
            if (std::string(tag_type) == key) {
                in_tag_types = true;
                break;
            }
        }
        if (!in_tag_types) return Status::Error("解析 " + path + " 时出错：tag key " + key + " 不在八类标签内");
        for (const auto& tr : tag_rules)
            if (tr.key == key) return Status::Error("解析 " + path + " 时出错：tag key " + key + " 重复");

        std::string name;
        st = get_string(*tag, "name", &name);
        if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);

        std::vector<std::string> keywords;
        st = get_string_array(*tag, "kw", &keywords);
        if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);
        if (key != "other" && keywords.size() == 0)
            return Status::Error("解析 " + path + " 时出错：keywords 在 key 不是 other 时必须非空");

        TagRule tag_rule;
        tag_rule.key = key;
        tag_rule.name = name;
        tag_rule.keywords = std::move(keywords);

        tag_rules.push_back(std::move(tag_rule));
    }

    config->tags = std::move(tag_rules);
    config->tag_threshold = threshold;

    return Status::Ok();
}

Status load_fields(const std::string& path, Config* config) {
    if (config == nullptr) return Status::Error("Config 输出指针为空");

    std::string text;
    bool exists = false;
    Status st = read_file(path, &text, &exists);
    if (!st) return st;
    if (!exists) {
        text = kDefaultFieldsJson;
    }

    Json root;
    std::string json_err;
    if (!Json::parse(text, &root, &json_err)) {
        return Status::Error("fields.json:" + json_err);
    }

    std::vector<std::string> times;
    st = get_string_array(root, "time", &times);
    if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);

    std::vector<std::string> places;
    st = get_string_array(root, "place", &places);
    if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);

    std::vector<std::string> hosts;
    st = get_string_array(root, "host", &hosts);
    if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);

    std::vector<std::string> deadlines;
    st = get_string_array(root, "deadline", &deadlines);
    if (!st) return Status::Error("解析 " + path + " 时出错：" + st.msg);

    config->field_aliases["time"] = times;
    config->field_aliases["place"] = places;
    config->field_aliases["host"] = hosts;
    config->field_aliases["deadline"] = deadlines;

    return Status::Ok();
}

}  // namespace

Status create_default_config(const std::string& config_dir) {
    const std::string base_dir = config_dir.empty() ? kDefaultConfigDir : config_dir;

    Status st = ensure_dir(join_path(base_dir, kDefaultSitesJsonFileName));
    if (!st) return st;

    st = write_file(join_path(base_dir, kDefaultSitesJsonFileName), kDefaultSitesJson);
    if (!st) return st;

    st = write_file(join_path(base_dir, kDefaultTagsJsonFileName), kDefaultTagsJson);
    if (!st) return st;

    st = write_file(join_path(base_dir, kDefaultFieldsJsonFileName), kDefaultFieldsJson);
    if (!st) return st;

    return Status::Ok();
}

Status load_config(const std::string& config_dir, Config* out) {
    if (out == nullptr) return Status::Error("Config 输出指针为空");

    const std::string base_dir = config_dir.empty() ? kDefaultConfigDir : config_dir;
    Config config;

    Status st = load_sites(join_path(base_dir, kDefaultSitesJsonFileName), &config);
    if (!st) return st;

    st = load_tags(join_path(base_dir, kDefaultTagsJsonFileName), &config);
    if (!st) return st;

    st = load_fields(join_path(base_dir, kDefaultFieldsJsonFileName), &config);
    if (!st) return st;

    *out = std::move(config);
    return Status::Ok();
}

}  // namespace config
}  // namespace nc
