#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <Windows.h>
#include <iostream>
#include <fstream>
#include <sstream>

#include "util/status.h"
#include "web/server.h"
#include "net/http.h"
#include "parse/html.h"

namespace {

void report(const std::vector<nc::parse::Anchor>& anchors, const std::string& base, std::size_t bytes) {
    int text_count = 0;
    for (auto anchor : anchors) {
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
        std::cout << "pos=" << a.pos << " url=" << url << " item_key="<< item_key << " text=\"" << a.text << "\"\n";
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

int run_parse(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "用法：\n--parse --file <文件> [base_url]\n"
                     "--parse --absolute-url <href> <base_url>\n"
                     "--parse --normalize-url <url>";
        return 2;
    }
    std::string test_case = argv[2];
    if (test_case == "--file") {
        std::string html_str = read_file(argv[3]);
        if (html_str.empty()) {
            std::cerr << "读不到文件：" << argv[3] << "\n";
            return 1;
        }
        std::vector<nc::parse::Anchor> anchors = nc::parse::find_anchors(html_str);
        report(anchors, argc >= 5 ? argv[4] : std::string(), html_str.size());
    } else if (test_case == "--absolute-url") {
        std::cout << "base=" << argv[3] << "  href=" << argv[4]
                  << "  absolutize_url=" << nc::parse::absolutize_url(argv[3], argv[4]) << "\n";
    } else if (test_case == "--normalize-url") {
        std::cout << "original=" << argv[3] << "  normalized=" << nc::parse::normalize_url(argv[3]) << "\n";
    }
    return 0;
}

int run_fetch(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "用法：--fetch <base_url>\n";
        return 2;
    }

    nc::http::Http http;
    nc::http::HttpResult result = http.get(argv[2]);

    std::cout << "ok=" << result.ok << " status=" << result.status << " content_type=" << result.content_type
              << " charset=" << result.charset << " bytes=" << result.body.size() << " final_url=" << result.final_url
              << "\n";

    if (!result.error.empty()) {
        std::cerr << "error: " << result.error << "\n";
    }

    std::cout << result.body.substr(0, 200) << "\n";
    return result.ok ? 0 : 1;
}

int run_post(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "用法：--post <base_url>\n";
        return 2;
    }

    nc::http::Http http;
    nc::http::HttpRequest req;
    req.url = argv[2];
    req.method = "POST";
    req.content_type = "application/x-www-form-urlencoded";
    req.body = "test=1";

    nc::http::HttpResult result = http.request(req);

    std::cout << "ok=" << result.ok << " status=" << result.status << " content_type=" << result.content_type
              << " charset=" << result.charset << " bytes=" << result.body.size() << " final_url=" << result.final_url
              << "\n";

    if (!result.error.empty()) {
        std::cerr << "error: " << result.error << "\n";
    }

    std::cout << result.body.substr(0, 600) << "\n";
    return result.ok ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    ::SetConsoleOutputCP(CP_UTF8);

    std::string cmd = (argc > 1) ? argv[1] : std::string();

    if (cmd == "--fetch") {
        run_fetch(argc, argv);
    }
    if (cmd == "--post") {
        run_post(argc, argv);
    }
    if (cmd == "--parse") {
        run_parse(argc, argv);
    }

    if (cmd.empty()) {
        nc::Status st = nc::web::run_hello_server(8787);
        if (!st) {
            std::cerr << st.msg << "\n";
            return 1;
        }
    }

    return 0;
}
