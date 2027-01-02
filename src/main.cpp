#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <map>
#include <string>
#include <vector>
#include <Windows.h>
#include <iostream>
#include <fstream>
#include <sstream>

#include "model/types.h"
#include "util/date.h"
#include "util/status.h"
#include "web/server.h"
#include "net/http.h"
#include "parse/html.h"
#include "parse/list.h"
#include "store/db.h"
#include "app/config.h"
#include "app/crawl.h"

int run_self_test();

namespace {

struct Args {
    std::vector<std::string> pos;                         // 位置参数
    std::map<std::string, std::vector<std::string>> opt;  // 选项名:值

    std::string get(const std::string& name, const std::string& fallback) const {
        auto it = opt.find(name);
        if (it == opt.end() || it->second.empty()) {
            return fallback;
        }
        return it->second[0];
    }
    std::vector<std::string> all(const std::string& name) const {
        auto it = opt.find(name);
        if (it == opt.end()) {
            return std::vector<std::string>();
        }
        return it->second;
    }
};

static const char* USAGE_TEST = "test <parse|net|crawl> [参数...]";
static const char* USAGE_NET = "test net <子命令> [参数...]";
static const char* USAGE_NET_FETCH = "test net fetch <url>";
static const char* USAGE_NET_POST = "test net post <url>";
static const char* USAGE_PARSE = "test parse <子命令> [参数...]";
static const char* USAGE_PARSE_ANCHORS = "test parse anchors <文件> [--base <url>]";
static const char* USAGE_PARSE_ABSOLUTE = "test parse absolute <base_url> <href>";
static const char* USAGE_PARSE_NORMALIZE = "test parse normalize <url>";
static const char* USAGE_PARSE_BLOCKS = "test parse blocks <文件> --class <hint> [...]";
static const char* USAGE_PARSE_LIST =
    "test parse list <文件> --base <url> [--site <site>] [--channel <channel>] [--item-class <hint>]... [--date-class "
    "<hint>]...";
static const char* USAGE_CRAWL = "test crawl <子命令> [参数...]";
static const char* USAGE_CRAWL_PENDING = "test crawl pending <db_path>";
static const char* USAGE_CRAWL_LIST = "test crawl list <db_path>";
// static const char* USAGE_

Args parse_args(int argc, char** argv, int first) {
    // 从 argv[first] 开始解析
    // --name value 进 opt，其余的进 pos
    Args args;
    int i = first;
    while (i < argc) {
        std::string token = argv[i];
        if (token.size() > 2 && token.compare(0, 2, "--") == 0) {
            std::string name = token.substr(2);
            if (i + 1 < argc && !(argv[i + 1][0] == '-' && argv[i + 1][1] == '-')) {
                args.opt[name].push_back(argv[i + 1]);
                i += 2;
            } else {
                args.opt[name].push_back("");  // 开关，默认无值
                i++;
            }
        } else {
            args.pos.push_back(token);
            i++;
        }
    }
    return args;
}

void cmd_error(const std::string& msg, const char* usage = nullptr, const char* more = nullptr) {
    std::cerr << "错误：" << msg << "\n";
    if (usage) std::cerr << "用法：" << usage << "\n";
    if (more) std::cerr << more << "\n";
    return;
}

/*=== parse 部分 ===*/
void report_parse_anchors(const std::vector<nc::parse::Anchor>& anchors, const std::string& base, std::size_t bytes) {
    int text_count = 0;
    for (const auto& anchor : anchors) {
        if (!anchor.text.empty()) {
            text_count++;
        }
    }
    std::cout << "bytes=" << bytes << " anchors=" << anchors.size() << " texts=" << text_count << "\n";

    std::cout << "前五条数据：\n";
    for (size_t i = 0; i < 5 && i < anchors.size(); i++) {
        const nc::parse::Anchor& a = anchors[i];
        std::string url = base.empty() ? a.href : nc::parse::absolutize_url(base, a.href);
        std::string item_key = nc::parse::normalize_url(url);
        std::cout << "pos=" << a.pos << " url=" << url << " item_key=" << item_key << " text=\"" << a.text << "\"\n";
    }
}

void report_parse_blocks(const std::vector<nc::parse::Block>& blocks, std::size_t bytes) {
    std::cout << "bytes=" << bytes << " blocks=" << blocks.size() << "\n";

    std::cout << "前五条数据：\n";
    for (size_t i = 0; i < 5 && i < blocks.size(); i++) {
        const nc::parse::Block& b = blocks[i];
        std::size_t html_size = b.html.size();
        std::cout << "pos=" << b.pos << " html_size=" << html_size
                  << " html(:200)=" << b.html.substr(0, (200 < html_size ? 200 : html_size)) << "\n";
    }
}

void report_parse_list(const nc::parse::ParseResult& result, std::size_t bytes) {
    std::cout << "bytes=" << bytes << " items=" << result.items.size() << " candidates=" << result.candidates
              << " strategy=" << result.strategy << " error=" << result.error << "\n";

    std::cout << "前五条item：\n";
    for (size_t i = 0; i < 5 && i < result.items.size(); i++) {
        const nc::RawItem& item = result.items[i];
        std::cout << "url=" << item.url << " site=" << item.site << " channel=" << item.channel << " date=" << item.date
                  << " title=" << item.title << "\n";
    }
}

std::string read_file(const std::string& path) {
    std::ifstream in(path.c_str(), std::ios::binary);
    if (!in) {
        return std::string();
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

int cmd_parse_anchors(const Args& args) {
    if (args.pos.size() != 2) {
        cmd_error("命令有误", USAGE_PARSE_ANCHORS);
        return 2;
    }
    std::string html_str = read_file(args.pos[1]);
    if (html_str.empty()) {
        cmd_error("读不到文件：" + args.pos[1], nullptr);
        return 1;
    }
    auto anchors = nc::parse::find_anchors(html_str);
    report_parse_anchors(anchors, args.get("base", ""), html_str.size());
    return 0;
}

int cmd_parse_absolute(const Args& args) {
    if (args.pos.size() != 3) {
        cmd_error("命令有误", USAGE_PARSE_ABSOLUTE);
        return 2;
    }
    std::cout << "base=" << args.pos[1] << "  href=" << args.pos[2] << "  absolutize_url=\""
              << nc::parse::absolutize_url(args.pos[1], args.pos[2]) << "\"\n";
    return 0;
}

int cmd_parse_normalize(const Args& args) {
    if (args.pos.size() != 2) {
        cmd_error("命令有误", USAGE_PARSE_NORMALIZE);
        return 2;
    }
    std::cout << "original=" << args.pos[1] << "  normalized=" << nc::parse::normalize_url(args.pos[1]) << "\n";
    return 0;
}

int cmd_parse_blocks(const Args& args) {
    if (args.pos.size() != 2) {
        cmd_error("命令有误", USAGE_PARSE_BLOCKS);
        return 2;
    }
    auto class_items = args.all("class");
    if (class_items.empty()) {
        cmd_error("至少需要一个 hint", USAGE_PARSE_BLOCKS);
        return 2;
    }
    std::string html_str = read_file(args.pos[1]);
    if (html_str.empty()) {
        cmd_error("读不到文件：" + args.pos[1]);
        return 1;
    }
    auto blocks = nc::parse::find_blocks(html_str, class_items);
    report_parse_blocks(blocks, html_str.size());
    return 0;
}

int cmd_parse_list(const Args& args) {
    if (args.pos.size() != 2) {
        cmd_error("命令有误", USAGE_PARSE_LIST);
        return 2;
    }

    std::string html_str = read_file(args.pos[1]);
    if (html_str.empty()) {
        cmd_error("读不到文件：" + args.pos[1]);
        return 1;
    }

    std::string base = args.get("base", std::string());
    if (base.empty()) {
        cmd_error("缺少 --base", USAGE_PARSE_LIST);
        return 2;
    }
    std::string site = args.get("site", std::string());
    std::string channel = args.get("channel", std::string());
    auto item_class = args.all("item-class");
    for (auto i_item : item_class) {
        if (i_item.empty()) {
            cmd_error("item-class 必须有值", USAGE_PARSE_LIST);
            return 2;
        }
    }
    auto date_class = args.all("date-class");
    for (auto i_date : date_class) {
        if (i_date.empty()) {
            cmd_error("date-class 必须有值", USAGE_PARSE_LIST);
            return 2;
        }
    }
    std::string today = nc::date::now_string();
    int year = 2026;
    if (today.size() >= 4) {
        year = (today[0] - '0') * 1000 + (today[1] - '0') * 100 + (today[2] - '0') * 10 + (today[3] - '0');
    } else {
        std::cerr << "获取当前年份失败，使用默认值 2026";
    }
    nc::parse::ListHints hints = {item_class, date_class, year};

    nc::parse::ParseResult result = nc::parse::parse_list(html_str, base, hints, site, channel);
    report_parse_list(result, html_str.size());
    return 0;
}

int cmd_parse(const Args& args) {
    if (args.pos.empty()) {
        cmd_error("命令有误", USAGE_PARSE);
        return 2;
    }
    const std::string& sub = args.pos[0];

    if (sub == "anchors") {
        return cmd_parse_anchors(args);
    }
    if (sub == "absolute") {
        return cmd_parse_absolute(args);
    }
    if (sub == "normalize") {
        return cmd_parse_normalize(args);
    }
    if (sub == "blocks") {
        return cmd_parse_blocks(args);
    }
    if (sub == "list") {
        return cmd_parse_list(args);
    }
    cmd_error("未知子命令", USAGE_PARSE);
    return 2;
}

/*=== net 部分 ===*/
int cmd_net_fetch(const Args& args) {
    if (args.pos.size() != 2) {
        cmd_error("命令有误", USAGE_NET_FETCH);
        return 2;
    }

    nc::http::Http http;
    nc::http::HttpResult result = http.get(args.pos[1]);

    std::cout << "ok=" << result.ok << " status=" << result.status << " content_type=" << result.content_type
              << " charset=" << result.charset << " bytes=" << result.body.size() << " final_url=" << result.final_url
              << "\n";

    if (!result.error.empty()) {
        cmd_error(result.error);
    }

    std::cout << result.body.substr(0, (result.body.size() < 600 ? result.body.size() : 600)) << "\n";
    return result.ok ? 0 : 1;
}

int cmd_net_post(const Args& args) {
    if (args.pos.size() != 2) {
        cmd_error("命令有误", USAGE_NET_POST);
        return 2;
    }

    nc::http::Http http;
    nc::http::HttpRequest req;
    req.url = args.pos[1];
    req.method = "POST";
    req.content_type = "application/x-www-form-urlencoded";
    req.body = "test=1";

    nc::http::HttpResult result = http.request(req);

    std::cout << "ok=" << result.ok << " status=" << result.status << " content_type=" << result.content_type
              << " charset=" << result.charset << " bytes=" << result.body.size() << " final_url=" << result.final_url
              << "\n";

    if (!result.error.empty()) {
        cmd_error(result.error);
    }

    std::cout << result.body.substr(0, (result.body.size() < 600 ? result.body.size() : 600)) << "\n";
    return result.ok ? 0 : 1;
}

int cmd_net(const Args& args) {
    if (args.pos.empty()) {
        cmd_error("命令有误", USAGE_NET);
        return 2;
    }
    const std::string& sub = args.pos[0];

    if (sub == "fetch") {
        return cmd_net_fetch(args);
    }
    if (sub == "post") {
        return cmd_net_post(args);
    }
    cmd_error("未知子命令", USAGE_NET);
    return 2;
}

/*=== crawl 部分 ===*/

int cmd_crawl_pending(const Args& args) {
    if (args.pos.size() != 2) {
        cmd_error("命令有误", USAGE_CRAWL_PENDING);
        return 2;
    }

    nc::config::Config cfg;
    nc::Status st = nc::config::load_config("", &cfg);
    if (!st) {
        std::cerr << "错误：" << st.msg << "\n";
        return 1;
    }

    nc::db::Db db;
    st = db.open(args.pos[1]);
    if (!st) {
        std::cerr << "错误：" << st.msg << "\n";
        return 1;
    }
    st = db.migrate();
    if (!st) {
        std::cerr << "错误：" << st.msg << "\n";
        return 1;
    }

    int before = 0;
    st = db.count_pending(&before);
    if (!st) {
        std::cerr << "错误：" << st.msg << "\n";
        return 1;
    }

    nc::http::Http http(cfg.timeout_ms, cfg.rate_limit_ms);

    int processed = 0;
    st = nc::crawl::crawl_pending_details(cfg, db, http, &processed);
    if (!st) {
        std::cerr << "错误：" << st.msg << "\n";
        return 1;
    }

    int after = 0;
    st = db.count_pending(&after);
    if (!st) {
        std::cerr << "错误：" << st.msg << "\n";
        return 1;
    }

    std::cout << "待抓 " << before << " 条，本次处理 " << processed << " 条，剩余 " << after << " 条\n";
    return 0;
}

int cmd_crawl_list(const Args& args) {
    if (args.pos.size() != 2) {
        cmd_error("命令有误", USAGE_CRAWL_LIST);
        return 2;
    }

    nc::config::Config cfg;
    nc::Status st = nc::config::load_config("", &cfg);
    if (!st) {
        std::cerr << "错误：" << st.msg << "\n";
        return 1;
    }

    nc::db::Db db;
    st = db.open(args.pos[1]);
    if (!st) {
        std::cerr << "错误：" << st.msg << "\n";
        return 1;
    }
    st = db.migrate();
    if (!st) {
        std::cerr << "错误：" << st.msg << "\n";
        return 1;
    }

    nc::http::Http http(cfg.timeout_ms, cfg.rate_limit_ms);
    nc::crawl::ListStats stats;
    st = nc::crawl::crawl_lists(cfg, db, http, &stats);
    if (!st) {
        std::cerr << "错误：" << st.msg << "\n";
        return 1;
    }

    std::cout << "栏目 " << stats.channels << " 个，成功 " << stats.ok << " 个，失败 " << stats.failed << " 个，解析 "
              << stats.parsed << " 条，新增 " << stats.added << " 条\n";

    if (!stats.last_error.empty()) {
        std::cerr << "最近错误：" << stats.last_error << "\n";
    }
    return 0;
}

int cmd_crawl(const Args& args) {
    if (args.pos.empty()) {
        cmd_error("命令有误", USAGE_CRAWL);
    }
    const std::string& sub = args.pos[0];

    if (sub == "pending") {
        return cmd_crawl_pending(args);
    }

    if (sub == "list") {
        return cmd_crawl_list(args);
    }

    cmd_error("未知子命令", USAGE_CRAWL);
    return 2;
}

int cmd_test(const Args& args) {
    if (args.pos.empty()) {
        cmd_error("命令有误", USAGE_TEST);
        return 2;
    }

    std::string group = args.pos[0];
    Args sub = args;
    sub.pos.erase(sub.pos.begin());  // 去掉 parse/net，后面仍从 pos[0] 读子命令

    if (group == "parse") {
        return cmd_parse(sub);
    }
    if (group == "net") {
        return cmd_net(sub);
    }

    if (group == "crawl") {
        return cmd_crawl(sub);
    }

    cmd_error("未知子命令", USAGE_TEST);
    return 2;
}

/*=== help 部分 ===*/
int print_help() {
    struct Entry {  // 直接手搓 cout 格式太丑陋了，用自动化格式
        const char* usage;
        const char* desc;
    };
    const Entry entries[] = {
        {"", "启动本地服务"},
        {"help", "显示本地帮助"},
        {"self-test", "运行离线自测"},
        {USAGE_TEST, "开发调试命令"},
        {USAGE_NET_FETCH, "抓取页面，打印状态码、类型和正文前 600 字节"},
        {USAGE_NET_POST, "发一条 test=1 的表单 POST，打印响应摘要"},
        {USAGE_PARSE_ANCHORS, "打印 Anchor 总数、有文字条数和前 5 条"},
        {USAGE_PARSE_ABSOLUTE, "按 base_url 把 href 补成绝对 url"},
        {USAGE_PARSE_NORMALIZE, "打印归一化后的 item_key"},
        {USAGE_PARSE_BLOCKS, "按 class hint 切块，打印块数和前 5 块"},
        {USAGE_PARSE_LIST, "按解析列表页，打印条目数、候选数、策略和前 5 条"},
        {USAGE_CRAWL, "抓取命令"},
        {USAGE_CRAWL_PENDING, "跑一轮待抓详情队列，打印处理前后条数"},
        {USAGE_CRAWL_LIST, ""},
    };
    const Entry options[] = {
        {"--base <url>", "当前列表页的地址，用来把相对链接补成绝对 URL（parse anchors / parse list 用）"},
        {"--class <hint>", "parse blocks 的条目块 class 提示，可以重复"},
        {"--site <site>", "parse list 表示当前列表页的站点 key，可省略"},
        {"--channel <channel>", "parse list 表示当前列表页的栏目 key，可以重复"},
        {"--item-class <hint>", "parse list 的条目块 class 提示，可以重复；不传该项时走 anchor-window"},
        {"--date-class <hint>", "parse list 的块内日期元素 class 提示，可以重复；不传该项时用块内整段文本找日期"},
    };
    std::cout << "seu-noticard 东南大学通知台\n"
                 "\n"
                 "不带参数运行会启动本地服务，test 开头的命令用于开发测试\n"
                 "\n"
                 "用法：\n";
    for (const auto& entry : entries) {
        std::cout << "  seu-noticard";
        if (entry.usage[0] != '\0') {
            std::cout << " " << entry.usage;
        }
        std::cout << "\n      " << entry.desc << "\n";
    }

    std::cout << "\n"
                 "选项：\n";
    for (const auto& option : options) {
        std::cout << "  " << option.usage << "\n      " << option.desc << "\n";
    }
    std::cout << "\n"
                 "退出码：0 成功，1 运行失败，2 用法错误\n";
    return 0;
}

/*=== 正常运行 ===*/
int run_server(int port = 8787) {
    nc::Status st = nc::web::run_hello_server(port);
    if (!st) {
        std::cerr << st.msg << "\n";
        return 1;
    }
    return 0;
}
}  // namespace

int main(int argc, char** argv) {
    ::SetConsoleOutputCP(CP_UTF8);

    if (argc < 2) {
        return run_server();
    }

    std::string cmd = argv[1];
    Args args = parse_args(argc, argv, 2);

    if (cmd == "test") {
        return cmd_test(args);
    }
    if (cmd == "self-test") {
        return run_self_test();
    }
    if (cmd == "help" || cmd == "--help") {
        return print_help();
    }

    std::cerr << "未知命令：" << cmd << "\n运行 help 查看用法\n";

    return 2;
}
